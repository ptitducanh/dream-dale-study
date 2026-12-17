#include "director.h"

#include <algorithm>
#include <cmath>

#include <nlohmann/json.hpp>

#include "anim/animator_component.h"
#include "audio/audio_system.h"
#include "collision/character_controller_component.h"
#include "core/asset_paths.h"
#include "core/log.h"
#include "scene/scene_file.h"
#include "world_components.h"

namespace hv {

namespace {

using json = nlohmann::json;

constexpr float kTransferInterval = 0.07f;  // seconds per unit moved into a site or station: fast, but readable
constexpr float kPopupLife = 1.3f;
constexpr size_t kMaxPopups = 12;
constexpr float kGuideStickiness = 2.0f;  // metres another node must beat the current guide target by
constexpr float kLookHold = 2.6f;      // seconds the camera rests on a newly opened area
constexpr float kLookMaxReach = 16.f;  // metres: the glance never leaves the player far off screen

float flatDistance(bm::Vec3 a, bm::Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }

float cross2(float ax, float az, float bx, float bz) { return ax * bz - az * bx; }

// True when the straight walk a->b crosses the barrier line.
bool crossesBarrier(bm::Vec3 a, bm::Vec3 b, const Barrier& w) {
    const float d1 = cross2(w.x1 - w.x0, w.z1 - w.z0, a.x - w.x0, a.z - w.z0);
    const float d2 = cross2(w.x1 - w.x0, w.z1 - w.z0, b.x - w.x0, b.z - w.z0);
    const float d3 = cross2(b.x - a.x, b.z - a.z, w.x0 - a.x, w.z0 - a.z);
    const float d4 = cross2(b.x - a.x, b.z - a.z, w.x1 - a.x, w.z1 - a.z);
    return d1 * d2 < 0.f && d3 * d4 < 0.f;
}

void faceToward(bm::World& world, bm::ObjectHandle h, bm::Vec3 from, bm::Vec3 to) {
    bm::GameObject* o = world.get(h);
    const float dx = to.x - from.x, dz = to.z - from.z;
    if (!o || (dx == 0.f && dz == 0.f)) return;
    world.transforms().setLocalRotation(o->transform(), bm::quatFromEulerDegrees({0.f, std::atan2(dx, dz) * (180.f / bm::kPi), 0.f}));
}

}  // namespace

Director::Director(bm::World& world, const bm::ComponentRegistry& registry, bm::VfxSystem& vfx, bm::AudioSystem* audio,
                   Economy& economy)
    : m_world(world), m_registry(registry), m_vfx(vfx), m_audio(audio), m_econ(economy) {}

bool Director::loadVisuals(const std::string& relPath) {
    std::vector<unsigned char> bytes;
    if (!bm::readAsset(relPath, bytes)) {
        BM_LOG_ERROR("director: cannot read %s", relPath.c_str());
        return false;
    }
    const json j = json::parse(bytes.begin(), bytes.end(), nullptr, false);
    if (j.is_discarded() || !j.is_object() || !j.contains("buildings") || !j["buildings"].is_object()) {
        BM_LOG_ERROR("director: %s is not a visuals file", relPath.c_str());
        return false;
    }
    m_scaffoldJson = j.value("scaffold", json::array()).dump();
    for (const json& b : j.value("barriers", json::array())) {
        const json line = b.value("line", json::array()), gap = b.value("gap", json::array());
        if (line.size() != 4 || gap.size() != 2) continue;
        m_barriers.push_back({line[0].get<float>(), line[1].get<float>(), line[2].get<float>(), line[3].get<float>(),
                              gap[0].get<float>(), gap[1].get<float>()});
    }
    for (const json& r : j.value("regions", json::array())) {
        const json rect = r.value("rect", json::array());
        const std::string b = r.value("building", "");
        if (rect.size() != 4 || !m_econ.content().building(b)) {
            BM_LOG_WARN("director: region for '%s' ignored", b.c_str());
            continue;
        }
        m_regions.push_back({b, std::min(rect[0].get<float>(), rect[2].get<float>()), std::min(rect[1].get<float>(), rect[3].get<float>()),
                             std::max(rect[0].get<float>(), rect[2].get<float>()), std::max(rect[1].get<float>(), rect[3].get<float>())});
    }
    for (const auto& [id, v] : j["buildings"].items()) {
        if (!m_econ.content().building(id)) {
            BM_LOG_WARN("director: visuals for unknown building '%s' ignored", id.c_str());
            continue;
        }
        BuildingVisual bv;
        bv.radius = v.value("radius", 4.f);
        bv.partsJson = v.value("parts", json::array()).dump();
        bv.removes = v.value("removes", std::vector<std::string>{});
        const json look = v.value("look", json::array());
        if (look.size() == 2) {
            bv.hasLook = true;
            bv.look = {look[0].get<float>(), 0.f, look[1].get<float>()};
        }
        m_visuals[id] = std::move(bv);
    }
    return true;
}

void Director::start() {
    m_player = m_world.findObject("player");
    m_marker = m_world.findObject("guide_marker");
    m_bobber = m_world.findObject("fish_bobber");
    for (const BuildingDef& b : m_econ.content().buildings) {
        const bm::ObjectHandle h = m_world.findObject("site_" + b.id);
        const bm::GameObject* o = m_world.get(h);
        if (!o) {
            BM_LOG_WARN("director: the scene has no anchor 'site_%s'; that building cannot be shown", b.id.c_str());
            continue;
        }
        m_sites.push_back(Site{b.id, m_world.transforms().localPosition(o->transform()), Shown::Nothing, {}});
    }
    syncSites(false);
    // After the parts exist: a later stage may remove an earlier stage's parts (the Town Hall its foundation).
    for (const Site& s : m_sites) {
        if (m_econ.isBuilt(s.id)) removeUnlocked(s.id, false);
    }
    collectNodes();
}

// ---------------------------------------------------------------- sites

void Director::spawnParts(Site& site, const std::string& partsJson, const char* tag) {
    const json parts = json::parse(partsJson, nullptr, false);
    if (!parts.is_array() || parts.empty()) return;
    json scene = {{"objects", json::array()}};
    const std::string prefix = "b_" + site.id + "_" + tag + "_";
    int i = 0;
    for (json p : parts) {
        p["name"] = prefix + p.value("name", std::to_string(i));
        if (p.contains("parent")) p["parent"] = prefix + p["parent"].get<std::string>();
        json pos = p.value("position", json::array({0, 0, 0}));
        p["position"] = {pos[0].get<float>() + site.anchor.x, pos[1].get<float>() + site.anchor.y,
                         pos[2].get<float>() + site.anchor.z};
        scene["objects"].push_back(std::move(p));
        ++i;
    }
    const bm::SceneLoadResult r = bm::loadSceneFromString(scene.dump(), m_world, m_registry);
    if (!r.ok) {
        BM_LOG_ERROR("director: parts of '%s' failed to load: %s", site.id.c_str(), r.error.c_str());
        return;
    }
    site.objects.insert(site.objects.end(), r.objects.begin(), r.objects.end());
    m_nodesDirty = true;
}

void Director::removeUnlocked(const std::string& building, bool poof) {
    const auto it = m_visuals.find(building);
    if (it == m_visuals.end()) return;
    // An opened hedge and the clouds over the new land burst into puffs instead of blinking out (capped so a big
    // area does not start dozens of effects in one frame).
    constexpr size_t kMaxPuffs = 28;
    const size_t stride = std::max<size_t>(2, (it->second.removes.size() + kMaxPuffs - 1) / kMaxPuffs);
    size_t n = 0;
    for (const std::string& name : it->second.removes) {
        const bm::ObjectHandle h = m_world.findObject(name);
        bm::GameObject* o = m_world.get(h);
        if (!o) continue;
        if (poof && n++ % stride == 0) m_vfx.spawnOneShot("hedge_poof", m_world.transforms().worldPosition(o->transform()));
        m_world.destroyObject(h);
    }
    if (poof && n > 0) sound("chop");
}

void Director::syncSites(bool celebrate) {
    for (Site& site : m_sites) {
        const Shown want = m_econ.isBuilt(site.id) ? Shown::Built : (m_econ.siteAvailable(site.id) ? Shown::Scaffold : Shown::Nothing);
        if (want == site.shown) continue;
        for (const bm::ObjectHandle h : site.objects) m_world.destroyObject(h);
        site.objects.clear();
        const auto vis = m_visuals.find(site.id);
        if (want == Shown::Scaffold) {
            spawnParts(site, m_scaffoldJson, "scaffold");
        } else if (want == Shown::Built && vis != m_visuals.end()) {
            spawnParts(site, vis->second.partsJson, "built");
        }
        if (want == Shown::Built && celebrate) {
            removeUnlocked(site.id, true);
            if (vis != m_visuals.end() && vis->second.hasLook) {
                m_lookAt = vis->second.look;
                m_lookTime = kLookHold;
            }
            m_vfx.spawnOneShot("level_up", site.anchor);
            m_vfx.spawnOneShot("coin_burst", site.anchor + bm::Vec3{0, 1.5f, 0});
            sound("build", &site.anchor);
            if (bm::GameObject* p = m_world.get(m_player)) {
                if (auto* anim = p->getComponent<bm::AnimatorComponent>()) anim->setTrigger("cheer");
                // The new building has a collider where the player may stand: step out to the zone edge.
                const float radius = vis != m_visuals.end() ? vis->second.radius : 4.f;
                const float d = flatDistance(m_playerPos, site.anchor);
                if (d < radius * 0.8f) {
                    bm::Vec3 dir = d > 0.01f ? (m_playerPos - site.anchor) * (1.f / d) : bm::Vec3{0, 0, -1};
                    dir.y = 0.f;
                    if (auto* cc = p->getComponent<bm::CharacterControllerComponent>()) {
                        cc->teleport(site.anchor + dir * (radius * 0.95f));
                    }
                }
            }
        }
        site.shown = want;
    }
}

// ---------------------------------------------------------------- nodes

void Director::collectNodes() {
    m_nodes.clear();
    m_chests.clear();
    m_world.forEachObject([&](bm::GameObject& o) {
        if (o.getComponent<ResourceNodeComponent>()) m_nodes.push_back(o.handle());
        if (o.getComponent<ChestComponent>()) m_chests.push_back(o.handle());
    });
    m_nodesDirty = false;
}

float Director::reach(const std::string& kind) const {
    // Distance from the player to the node's origin at which strikes land; fields are wide, rocks are bulky.
    if (kind == "wheat") return 1.9f;
    if (kind == "rock" || kind == "oldstone") return 1.9f;
    return 1.5f;
}

void Director::updateNodes(float dt) {
    for (const bm::ObjectHandle h : m_nodes) {
        bm::GameObject* o = m_world.get(h);
        auto* n = o ? o->getComponent<ResourceNodeComponent>() : nullptr;
        const NodeDef* def = n ? m_econ.content().node(n->kind()) : nullptr;
        if (!def) continue;
        if (n->charges < 0) n->charges = def->charges;
        if (!n->spent()) continue;
        n->regrowLeft -= dt;
        if (n->regrowLeft > 0.f) continue;
        n->charges = def->charges;
        n->golden = m_econ.rollGolden(def->id);
        if (n->golden) n->glint = m_vfx.spawnAttached("staff_glint", h, {0.f, 1.2f, 0.f}, true);
    }
}

void Director::updateHarvest(float dt) {
    m_bagFullCooldown -= dt;
    if (m_zoneKind != ZoneKind::None) {
        m_strikeTarget = {};
        return;
    }
    bm::ObjectHandle best;
    float bestD = 1e9f;
    for (const bm::ObjectHandle h : m_nodes) {
        bm::GameObject* o = m_world.get(h);
        auto* n = o ? o->getComponent<ResourceNodeComponent>() : nullptr;
        if (!n || n->charges <= 0) continue;
        const float d = flatDistance(m_world.transforms().worldPosition(o->transform()), m_playerPos);
        if (d < reach(n->kind()) && d < bestD) {
            best = h;
            bestD = d;
        }
    }
    if (best != m_strikeTarget) {
        m_strikeTarget = best;
        m_strikeTimer = 0.f;
    }
    bm::GameObject* o = m_world.get(best);
    if (!o) return;
    auto* n = o->getComponent<ResourceNodeComponent>();
    const NodeDef* def = m_econ.content().node(n->kind());
    if (m_econ.bagFree() <= 0) {
        if (m_bagFullCooldown <= 0.f) {
            toast("Bag full! Sell, build or upgrade your bag.");
            sound("error");
            m_bagFullCooldown = 4.f;
        }
        return;
    }
    // The first strike comes quickly so walking up to a tree feels responsive.
    const float interval = def->strike / std::max(0.1f, m_econ.stat("strikeSpeed"));
    m_strikeTimer += dt;
    if (m_strikeTimer < interval) return;
    m_strikeTimer = 0.f;
    const bm::Vec3 at = m_world.transforms().worldPosition(o->transform());
    n->charges -= 1;
    const bool spent = n->charges == 0;
    const HarvestResult r = m_econ.harvest(n->kind(), n->golden, spent);
    BM_LOG_INFO("harvest: %s +%d (%s)", r.item.c_str(), r.amount, n->kind().c_str());
    n->punch();
    popup(at + bm::Vec3{0, 2.2f, 0}, "+" + std::to_string(r.amount) + " " + itemName(r.item), n->golden ? "gem" : "good");
    m_vfx.spawnOneShot("hit_spark", at + bm::Vec3{0, 1.0f, 0});
    sound(n->kind() == "tree" ? "chop" : (n->kind() == "wheat" ? "pick" : "mine"), &at);
    faceToward(m_world, m_player, m_playerPos, at);
    if (bm::GameObject* p = m_world.get(m_player)) {
        if (auto* anim = p->getComponent<bm::AnimatorComponent>()) anim->setTrigger("chop");
    }
    if (spent) {
        n->regrowLeft = n->regrowTotal = def->regrow;
        if (n->golden) {
            m_vfx.stop(n->glint);
            n->glint = {};
            n->golden = false;
            popup(at + bm::Vec3{0, 3.0f, 0}, "+1 Gem", "gem");
        }
    }
}

// ---------------------------------------------------------------- zones

void Director::updateZone(float dt) {
    m_zoneKind = ZoneKind::None;
    m_zone.clear();
    float bestD = 1e9f;
    const Site* in = nullptr;
    for (const Site& s : m_sites) {
        if (s.shown == Shown::Nothing) continue;
        if (m_econ.isBuilt(s.id)) {
            // A built unlock or milestone has no counter; it must not hide a site that shares its spot (the
            // Town Hall stands on its foundation).
            const FunctionType f = m_econ.content().building(s.id)->function;
            if (f == FunctionType::Unlock || f == FunctionType::Milestone) continue;
        }
        const auto vis = m_visuals.find(s.id);
        const float radius = vis != m_visuals.end() ? vis->second.radius : 4.f;
        const float d = flatDistance(m_playerPos, s.anchor);
        if (d < radius && d < bestD) {
            bestD = d;
            in = &s;
        }
    }
    if (!in) return;
    const BuildingDef* b = m_econ.content().building(in->id);
    if (!m_econ.isBuilt(in->id)) {
        m_zoneKind = ZoneKind::Site;
    } else {
        switch (b->function) {
            case FunctionType::Market: m_zoneKind = ZoneKind::Market; break;
            case FunctionType::Processor: m_zoneKind = ZoneKind::Processor; break;
            case FunctionType::Worker: m_zoneKind = ZoneKind::Worker; break;
            case FunctionType::Workshop: m_zoneKind = ZoneKind::Workshop; break;
            case FunctionType::Orders: m_zoneKind = ZoneKind::Orders; break;
            case FunctionType::Boost: m_zoneKind = ZoneKind::Well; break;
            case FunctionType::Fishing: m_zoneKind = ZoneKind::Pier; break;
            default: return;  // unlocks, fields and milestones have no counter to stand at
        }
    }
    m_zone = in->id;
    m_transferTimer += dt;
    if (m_transferTimer < kTransferInterval) return;
    m_transferTimer = 0.f;
    const bm::Vec3 top = in->anchor + bm::Vec3{0, 2.5f, 0};
    switch (m_zoneKind) {
        case ZoneKind::Site: {
            const Bag before = m_econ.remaining(in->id);
            if (const int n = m_econ.payStep(in->id)) {
                for (const auto& [id, left] : before) {
                    const Bag after = m_econ.remaining(in->id);
                    const auto a = after.find(id);
                    const int now = a == after.end() ? 0 : a->second;
                    if (now != left) popup(top, "-" + std::to_string(n) + " " + itemName(id), "spend");
                }
                sound("drop", &in->anchor);
                syncSites(true);  // shows the building the moment the last unit lands
            }
            break;
        }
        case ZoneKind::Processor: {
            const BuildingDef& bd = *b;
            const RecipeDef* r = m_econ.content().recipe(bd.recipe);
            if (m_econ.collectOne(in->id)) {
                popup(top, "+" + std::to_string(r->out.begin()->second) + " " + itemName(r->out.begin()->first));
                sound("pick", &in->anchor);
            } else if (m_econ.loadOne(in->id)) {
                sound("drop", &in->anchor);
            }
            break;
        }
        case ZoneKind::Worker:
            if (m_econ.collectWorkerOne(in->id)) {
                popup(top, "+1 " + itemName(b->worker.item));
                sound("pick", &in->anchor);
            }
            break;
        default: break;  // market, workshop and orders act through HUD buttons
    }
}

// ---------------------------------------------------------------- chests

void Director::updateChests(float dt) {
    for (const bm::ObjectHandle h : m_chests) {
        bm::GameObject* o = m_world.get(h);
        auto* c = o ? o->getComponent<ChestComponent>() : nullptr;
        if (!c) continue;
        auto* anim = o->getComponent<bm::AnimatorComponent>();
        const bm::Vec3 at = m_world.transforms().worldPosition(o->transform());
        if (c->open) {
            c->respawnLeft -= dt;
            if (c->respawnLeft <= 0.f) {
                c->open = false;
                if (anim) anim->setTrigger("close");
            }
            continue;
        }
        if (flatDistance(at, m_playerPos) > 1.9f) continue;
        const ChestResult r = m_econ.openChest();
        c->open = true;
        c->respawnLeft = m_econ.content().chests.respawn;
        if (anim) anim->setTrigger("open");
        m_vfx.spawnOneShot("chest_open", at);
        popup(at + bm::Vec3{0, 2.f, 0}, "+" + std::to_string(r.gold) + " Gold");
        if (r.gems > 0) popup(at + bm::Vec3{0, 2.8f, 0}, "+1 Gem", "gem");
        sound("coin", &at);
        BM_LOG_INFO("chest: opened +%d gold +%d gems", r.gold, r.gems);
    }
}

// ---------------------------------------------------------------- well and fishing

void Director::useWell() {
    if (m_zoneKind != ZoneKind::Well || !m_econ.useBoost(m_zone)) return;
    const BoostDef& d = m_econ.content().building(m_zone)->boost;
    m_vfx.spawnOneShot("potion_mana", m_playerPos);
    m_vfx.spawnOneShot("level_up", m_playerPos);
    popup(m_playerPos + bm::Vec3{0, 2.6f, 0}, "Swift as the wind! " + std::to_string(static_cast<int>(d.seconds)) + "s", "gem");
    sound("upgrade");
    if (bm::GameObject* p = m_world.get(m_player)) {
        if (auto* anim = p->getComponent<bm::AnimatorComponent>()) anim->setTrigger("cheer");
    }
    BM_LOG_INFO("well: boost x%.1f for %.0fs", d.speed, d.seconds);
}

void Director::updateBoost(float dt) {
    const bool on = m_econ.speedMultiplier() > 1.f;
    if (on) {
        // Dust kicked up behind the running player: the boost reads without a HUD timer.
        m_trailTimer -= dt;
        bm::GameObject* p = m_world.get(m_player);
        auto* cc = p ? p->getComponent<bm::CharacterControllerComponent>() : nullptr;
        if (m_trailTimer <= 0.f && cc && cc->horizontalSpeed() > 1.f) {
            m_trailTimer = 0.18f;
            m_vfx.spawnOneShot("dust_puff", m_playerPos + bm::Vec3{0, 0.1f, 0});
        }
    } else if (m_boostWasOn) {
        toast("The wind settles. The well refills soon.");
    }
    m_boostWasOn = on;
}

void Director::castLine() {
    if (m_zoneKind != ZoneKind::Pier || m_fishPhase != FishPhase::Idle) return;
    if (m_econ.bagFree() <= 0) {
        popup(m_playerPos + bm::Vec3{0, 2.4f, 0}, "Bag full", "spend");
        sound("error");
        return;
    }
    m_fishSite = m_zone;
    m_fishPhase = FishPhase::Waiting;
    // A bite comes after a short, varying wait: anticipation, not a timer the player can count.
    m_fishSeed = m_fishSeed * 6364136223846793005ull + 1442695040888963407ull;
    m_fishTimer = 1.0f + static_cast<float>((m_fishSeed >> 33) % 1000) / 1000.f * 1.6f;
    for (const Site& s : m_sites) {
        if (s.id == m_fishSite) m_bobberPos = s.anchor + bm::Vec3{3.4f, -0.05f, 0.f};  // piers face the river (+x)
    }
    m_vfx.spawnOneShot("splash", m_bobberPos);
    sound("drop", &m_bobberPos);
    if (bm::GameObject* p = m_world.get(m_player)) {
        if (auto* anim = p->getComponent<bm::AnimatorComponent>()) anim->setTrigger("cheer");
    }
}

void Director::endFishing() {
    m_fishPhase = FishPhase::Idle;
    if (bm::GameObject* b = m_world.get(m_bobber)) m_world.transforms().setLocalPosition(b->transform(), {0, -50, 0});
}

void Director::updateFishing(float dt) {
    if (m_fishPhase == FishPhase::Idle) return;
    bm::GameObject* bob = m_world.get(m_bobber);
    m_fishTimer -= dt;
    if (m_fishPhase == FishPhase::Waiting) {
        if (bob) {
            const float t = m_fishTimer * 6.f;
            m_world.transforms().setLocalPosition(bob->transform(), m_bobberPos + bm::Vec3{0, 0.05f * std::sin(t), 0});
        }
        if (m_fishTimer > 0.f) return;
        // A bite: the bobber dips, a "!" pops, and the catch starts.
        const BuildingDef* b = m_econ.content().building(m_fishSite);
        m_fishSeed = m_fishSeed * 6364136223846793005ull + 1442695040888963407ull;
        m_fishGame.start(m_econ.stat("rodZone") > 0.f ? m_econ.stat("rodZone") : 0.3f, b ? b->fishing.difficulty : 1.f, m_fishSeed);
        m_fishPhase = FishPhase::Reeling;
        popup(m_bobberPos + bm::Vec3{0, 1.6f, 0}, "!", "gem");
        m_vfx.spawnOneShot("splash", m_bobberPos);
        sound("pick", &m_bobberPos);
        return;
    }
    // Reeling: the bobber tugs with the fish.
    if (bob) {
        const float tug = (m_fishGame.fish() - 0.5f) * 0.6f;
        m_world.transforms().setLocalPosition(bob->transform(), m_bobberPos + bm::Vec3{-0.1f * std::sin(m_fishTimer * 23.f), -0.08f, tug});
    }
    switch (m_fishGame.update(dt, m_reelHeld)) {
        case FishingGame::Result::Playing: break;
        case FishingGame::Result::Caught: {
            const BuildingDef* b = m_econ.content().building(m_fishSite);
            const int n = m_econ.catchFish(m_fishSite);
            m_vfx.spawnOneShot("splash", m_bobberPos);
            m_vfx.spawnOneShot("coin_burst", m_playerPos + bm::Vec3{0, 1.2f, 0});
            popup(m_playerPos + bm::Vec3{0, 2.4f, 0}, "+" + std::to_string(n) + " " + itemName(b ? b->fishing.item : "fish"));
            sound("gem");
            if (bm::GameObject* p = m_world.get(m_player)) {
                if (auto* anim = p->getComponent<bm::AnimatorComponent>()) anim->setTrigger("cheer");
            }
            BM_LOG_INFO("fishing: caught %d", n);
            endFishing();
            break;
        }
        case FishingGame::Result::Lost:
            m_vfx.spawnOneShot("splash", m_bobberPos);
            popup(m_playerPos + bm::Vec3{0, 2.4f, 0}, "It got away!", "spend");
            sound("error");
            BM_LOG_INFO("fishing: lost one");
            endFishing();
            break;
    }
}

// ---------------------------------------------------------------- actions from the HUD

void Director::sell(const std::string& item) {
    const int n = m_econ.count(item);
    if (const int gold = m_econ.sell(item, n)) {
        popup(m_playerPos + bm::Vec3{0, 2.4f, 0}, "+" + std::to_string(gold) + " Gold");
        m_vfx.spawnOneShot("coin_burst", m_playerPos + bm::Vec3{0, 1.2f, 0});
        sound("coin");
        BM_LOG_INFO("market: sold %d %s for %d gold", n, item.c_str(), gold);
    }
}

void Director::buyUpgrade(const std::string& id) {
    if (m_econ.buyUpgrade(id)) {
        m_vfx.spawnOneShot("level_up", m_playerPos);
        sound("upgrade");
    } else {
        sound("error");
    }
}

void Director::deliverOrder(size_t slot) {
    if (m_econ.deliverOrder(slot)) {
        m_vfx.spawnOneShot("coin_burst", m_playerPos + bm::Vec3{0, 1.2f, 0});
        sound("coin");
    } else {
        sound("error");
    }
}

// ---------------------------------------------------------------- feedback

void Director::handleEvents() {
    for (const EconomyEvent& e : m_econ.takeEvents()) {
        BM_LOG_INFO("event: %s", e.text.c_str());
        switch (e.kind) {
            case EconomyEvent::Kind::QuestDone:
                m_banners.push_back(e.text);
                m_vfx.spawnOneShot("level_up", m_playerPos);
                sound("quest");
                break;
            case EconomyEvent::Kind::Built:
            case EconomyEvent::Kind::ChainDone: m_banners.push_back(e.text); break;
            case EconomyEvent::Kind::QuestStarted: toast("New goal: " + e.text); break;
            case EconomyEvent::Kind::Gem: sound("gem"); break;
            case EconomyEvent::Kind::OrderFilled:
            case EconomyEvent::Kind::Upgraded: toast(e.text); break;
            case EconomyEvent::Kind::LevelUp:
                // A rest beat: banner, burst and a cheer; the gold is already in the wallet.
                m_banners.push_back(e.text);
                m_vfx.spawnOneShot("level_up", m_playerPos);
                m_vfx.spawnOneShot("coin_burst", m_playerPos + bm::Vec3{0, 1.2f, 0});
                popup(m_playerPos + bm::Vec3{0, 2.6f, 0}, "LEVEL " + e.id, "gem");
                sound("upgrade");
                if (bm::GameObject* p = m_world.get(m_player)) {
                    if (auto* anim = p->getComponent<bm::AnimatorComponent>()) anim->setTrigger("cheer");
                }
                break;
        }
    }
}

float Director::walkDistance(bm::Vec3 from, bm::Vec3 to) const {
    // Through the gap of each wall (river, ruins wall) the straight line would cross: a target across the river is
    // as far as the walk over the bridge, not as the crow flies.
    for (const Barrier& w : m_barriers) {
        if (!crossesBarrier(from, to, w)) continue;
        const bm::Vec3 gap{w.gapX, 0.f, w.gapZ};
        return flatDistance(from, gap) + flatDistance(gap, to);
    }
    return flatDistance(from, to);
}

void Director::updateGuide() {
    m_hasGuide = false;
    m_guideHint.clear();
    m_guideSite.clear();
    m_keep.clear();
    bool gathering = false;
    const Content& c = m_econ.content();
    auto toSite = [&](const std::string& id) {
        for (const Site& s : m_sites) {
            if (s.id == id && s.shown != Shown::Nothing) {
                m_guide = s.anchor;
                m_guideSite = id;
                m_hasGuide = true;
                return true;
            }
        }
        return false;
    };
    auto toNode = [&](const std::string& kind, bool goldenOnly) {
        float best = 1e9f;
        bm::ObjectHandle pick;
        float keepD = 1e9f;  // the node picked last frame, if it still qualifies
        bm::Vec3 keepP{};
        for (const bm::ObjectHandle h : m_nodes) {
            bm::GameObject* o = m_world.get(h);
            auto* n = o ? o->getComponent<ResourceNodeComponent>() : nullptr;
            if (!n || n->charges <= 0 || (goldenOnly && !n->golden) || (!kind.empty() && n->kind() != kind)) continue;
            const bm::Vec3 p = m_world.transforms().worldPosition(o->transform());
            if (locked(p)) continue;
            const float d = walkDistance(m_playerPos, p);
            if (h == m_guideNode) {
                keepD = d;
                keepP = p;
            }
            if (d < best) {
                best = d;
                m_guide = p;
                pick = h;
            }
        }
        // Stick with last frame's node unless another is clearly closer: two nodes at the same distance would
        // otherwise swap every frame (the arrow flickers and a player heading for one is told to turn back).
        if (keepD < best + kGuideStickiness) {
            m_guide = keepP;
            pick = m_guideNode;
            best = keepD;
        }
        m_guideNode = pick;
        m_hasGuide = best < 1e9f;
        gathering = m_hasGuide;
        return m_hasGuide;
    };
    auto toChest = [&] {
        float best = 1e9f;
        for (const bm::ObjectHandle h : m_chests) {
            bm::GameObject* o = m_world.get(h);
            auto* ch = o ? o->getComponent<ChestComponent>() : nullptr;
            if (!ch || ch->open) continue;
            const bm::Vec3 p = m_world.transforms().worldPosition(o->transform());
            if (locked(p)) continue;
            if (flatDistance(p, m_playerPos) < best) {
                best = flatDistance(p, m_playerPos);
                m_guide = p;
                m_hasGuide = true;
            }
        }
        return best < 1e9f;
    };
    auto sellable = [&] {
        for (const auto& [item, n] : m_econ.state().bag)
            if (n > 0 && !m_keep.count(item)) return true;
        return false;
    };
    // Points at the next step toward holding more of `item`: a node, a station that makes it, the market for gold.
    auto supply = [&](auto&& self, const std::string& item, int depth) -> bool {
        if (item == "gold") {
            if (m_econ.isBuilt("market") && sellable()) {
                m_guideHint = "Sell goods for gold";
                return toSite("market");
            }
            m_guideHint = "Gather goods to sell";
            return toNode("tree", false);
        }
        if (item == "gems") {
            m_guideHint = "Find golden trees and rocks";
            if (toNode("", true)) return true;
            // An order that pays a gem: deliver it, or fetch what it asks for (never wait at the board idle).
            for (const Order& o : m_econ.state().orders) {
                if (o.item.empty() || o.gems <= 0) continue;
                m_keep.insert(o.item);
                if (m_econ.count(o.item) >= o.count) {
                    m_guideHint = "Deliver the gem order";
                    return toSite("board");
                }
                if (depth < 3 && self(self, o.item, depth + 1)) {
                    m_guideHint = "Gem order: " + itemName(o.item) + " " + std::to_string(m_econ.count(o.item)) + "/" +
                                  std::to_string(o.count);
                    return true;
                }
            }
            if (toChest()) {
                m_guideHint = "Open treasure chests for gems";
                return true;
            }
            m_guideHint = "Chop trees: they can regrow golden";
            return toNode("tree", false);
        }
        // Fish come from a pier, one cast at a time.
        for (const BuildingDef& b : c.buildings) {
            if (b.function == FunctionType::Fishing && b.fishing.item == item && m_econ.isBuilt(b.id) && m_econ.bagFree() > 0) {
                m_guideHint = "Cast a line at the " + b.name;
                return toSite(b.id);
            }
        }
        for (const auto& [kind, def] : c.nodes) {
            if (def.item == item && kind != "oldstone" && m_econ.bagFree() > 0 && toNode(kind, false)) {
                m_guideHint = "Need " + itemName(item);
                return true;
            }
        }
        for (const BuildingDef& b : c.buildings) {
            const RecipeDef* r = b.function == FunctionType::Processor && m_econ.isBuilt(b.id) ? c.recipe(b.recipe) : nullptr;
            if (!r || !r->out.count(item)) continue;
            const ProcessorState* ps = m_econ.processor(b.id);
            const std::string& input = r->in.begin()->first;
            if ((ps && (ps->output > 0 || ps->running)) || m_econ.count(input) > 0) {
                m_guideHint = "Make " + itemName(item) + " here";
                return toSite(b.id);
            }
            m_keep.insert(input);
            return depth < 3 && self(self, input, depth + 1);
        }
        return false;
    };

    const QuestDef* q = m_econ.currentQuest();
    if (q) {
        switch (q->type) {
            case QuestType::Build: {
                if (!m_econ.siteAvailable(q->key)) break;
                const Bag rem = m_econ.remaining(q->key);
                for (const auto& [item, left] : rem) m_keep.insert(item);
                // Carry as much as the bag holds, then pay it in; currencies last.
                for (const auto& [item, left] : rem) {
                    const ItemDef* def = c.item(item);
                    if (def && !def->currency && m_econ.count(item) < left && m_econ.bagFree() > 0 && supply(supply, item, 0)) break;
                }
                if (m_hasGuide) break;
                for (const auto& [item, left] : rem) {
                    if (m_econ.count(item) > 0) {
                        toSite(q->key);
                        break;
                    }
                }
                if (m_hasGuide) break;
                for (const auto& [item, left] : rem)
                    if (m_econ.count(item) < left && supply(supply, item, 0)) break;
                break;
            }
            case QuestType::Craft:
                m_keep.insert(q->key);
                supply(supply, q->key, 0);
                break;
            case QuestType::Sell:
                supply(supply, "gold", 0);
                break;
            case QuestType::Upgrade: {
                bool affordable = false;
                for (const UpgradeDef& u : c.upgrades) {
                    if (!q->key.empty() && u.id != q->key) continue;  // the goal names one upgrade
                    const auto cost = m_econ.upgradeVisible(u.id) ? m_econ.upgradeCost(u.id) : std::nullopt;
                    affordable = affordable || (cost && m_econ.canAfford(*cost));
                }
                if (!affordable || !toSite("workshop")) supply(supply, "gold", 0);
                break;
            }
            case QuestType::Order: {
                const Order* easiest = nullptr;
                for (const Order& o : m_econ.state().orders) {
                    if (o.item.empty()) continue;
                    m_keep.insert(o.item);
                    if (m_econ.count(o.item) >= o.count) easiest = &o;
                    else if (!easiest || o.count - m_econ.count(o.item) < easiest->count - m_econ.count(easiest->item)) easiest = &o;
                }
                if (easiest && m_econ.count(easiest->item) >= easiest->count) toSite("board");
                else if (easiest) supply(supply, easiest->item, 0);
                break;
            }
            case QuestType::Have:
                supply(supply, q->key, 0);
                break;
            case QuestType::Gather:
                m_keep.insert(q->key);
                if (q->target.rfind("node:", 0) == 0) toNode(q->target.substr(5), false);
                else supply(supply, q->key, 0);
                break;
            case QuestType::Chest:
                toChest();
                break;
            case QuestType::Use:
                if (const BuildingDef* ub = c.building(q->key)) m_guideHint = "Use the " + ub->name;
                toSite(q->key);
                break;
        }
        if (!m_hasGuide && q->target.rfind("site:", 0) == 0) toSite(q->target.substr(5));
    }
    // A full bag cannot gather: empty it at the market first.
    if (m_econ.bagFree() <= 0 && (gathering || !m_hasGuide) && m_econ.isBuilt("market")) {
        m_hasGuide = false;
        m_guideHint = "Bag full: sell at the Market";
        toSite("market");
    }
    // The 3D marker: a glint over the target, or tucked away under the ground.
    if (bm::GameObject* mk = m_world.get(m_marker)) {
        m_world.transforms().setLocalPosition(mk->transform(), m_hasGuide ? m_guide : bm::Vec3{0, -50, 0});
        if (!m_vfx.isAlive(m_markerFx)) m_markerFx = m_vfx.spawnAttached("staff_glint", m_marker, {0, 2.6f, 0}, true);
    }
}

bool Director::locked(bm::Vec3 p) const {
    for (const Region& r : m_regions) {
        if (p.x >= r.x0 && p.x <= r.x1 && p.z >= r.z0 && p.z <= r.z1 && !m_econ.isBuilt(r.building)) return true;
    }
    return false;
}

std::vector<OpenSite> Director::openSites(float range) const {
    std::vector<OpenSite> out;
    for (const Site& s : m_sites) {
        if (s.shown == Shown::Scaffold && flatDistance(s.anchor, m_playerPos) < range) out.push_back({s.id, s.anchor});
    }
    std::sort(out.begin(), out.end(), [&](const OpenSite& a, const OpenSite& b) {
        return flatDistance(a.anchor, m_playerPos) < flatDistance(b.anchor, m_playerPos);
    });
    return out;
}

bm::Vec3 Director::cameraOffset() const {
    if (m_lookTime <= 0.f) return {};
    bm::Vec3 d = m_lookAt - m_playerPos;
    d.y = 0.f;
    const float len = std::hypot(d.x, d.z);
    return len > kLookMaxReach ? d * (kLookMaxReach / len) : d;
}

bool Director::guide(bm::Vec3& target) const {
    if (m_hasGuide) target = m_guide;
    return m_hasGuide;
}

void Director::popup(bm::Vec3 at, std::string text, const char* style) {
    if (m_popups.size() >= kMaxPopups) m_popups.erase(m_popups.begin());
    m_popups.push_back(Popup{at, std::move(text), style, 0.f});
}

void Director::toast(std::string text) { m_toasts.push_back(std::move(text)); }

std::vector<std::string> Director::takeToasts() {
    std::vector<std::string> out;
    out.swap(m_toasts);
    return out;
}

std::vector<std::string> Director::takeBanners() {
    std::vector<std::string> out;
    out.swap(m_banners);
    return out;
}

std::string Director::itemName(const std::string& id) const {
    const ItemDef* d = m_econ.content().item(id);
    return d ? d->name : id;
}

void Director::sound(const char* name, const bm::Vec3* at) {
    if (!m_audio || !m_audio->has(name)) return;
    if (at) {
        m_audio->playAt(name, *at);
    } else {
        m_audio->play(name);
    }
}

// ---------------------------------------------------------------- frame

void Director::update(float dt) {
    bm::GameObject* p = m_world.get(m_player);
    if (!p) return;
    m_playerPos = m_world.transforms().worldPosition(p->transform());
    if (auto* pc = p->getComponent<PlayerControllerComponent>()) {
        pc->setSpeed(m_econ.stat("moveSpeed") * m_econ.speedMultiplier());
        pc->setFrozen(m_fishPhase != FishPhase::Idle);
    }
    m_econ.advance(dt);
    if (m_nodesDirty) collectNodes();
    syncSites(true);
    updateNodes(dt);
    updateZone(dt);
    updateHarvest(dt);
    updateChests(dt);
    updateFishing(dt);
    updateBoost(dt);
    handleEvents();
    updateGuide();
    m_lookTime = std::max(0.f, m_lookTime - dt);
    for (Popup& pp : m_popups) pp.age += dt;
    std::erase_if(m_popups, [](const Popup& pp) { return pp.age > kPopupLife; });
}

}  // namespace hv
