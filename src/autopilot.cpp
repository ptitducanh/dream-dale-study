#include "autopilot.h"

#include <cmath>

#include "core/log.h"
#include "world_components.h"

namespace hv {

namespace {
constexpr float kNodeStop = 1.2f;  // inside harvest reach
constexpr float kActInterval = 0.25f;
constexpr float kGapApproach = 2.5f;  // waypoints this far either side of a gap

float cross(float ax, float az, float bx, float bz) { return ax * bz - az * bx; }

// True when segment p->q crosses segment a->b.
bool crosses(bm::Vec3 p, bm::Vec3 q, float ax, float az, float bx, float bz) {
    const float d1 = cross(bx - ax, bz - az, p.x - ax, p.z - az);
    const float d2 = cross(bx - ax, bz - az, q.x - ax, q.z - az);
    const float d3 = cross(q.x - p.x, q.z - p.z, ax - p.x, az - p.z);
    const float d4 = cross(q.x - p.x, q.z - p.z, bx - p.x, bz - p.z);
    return d1 * d2 < 0.f && d3 * d4 < 0.f;
}

// When a wall lies between the player and the target, the next waypoint is its gap: first the near side, then the far.
bm::Vec3 route(const std::vector<Barrier>& barriers, bm::Vec3 pos, bm::Vec3 target) {
    for (const Barrier& b : barriers) {
        if (!crosses(pos, target, b.x0, b.z0, b.x1, b.z1)) continue;
        const float lx = b.x1 - b.x0, lz = b.z1 - b.z0, len = std::hypot(lx, lz);
        float nx = -lz / len, nz = lx / len;  // wall normal, flipped to point at the player's side
        if (nx * (pos.x - b.gapX) + nz * (pos.z - b.gapZ) < 0.f) {
            nx = -nx;
            nz = -nz;
        }
        // Inside the gap's circle, head for the far side (no back-and-forth at the near waypoint).
        if (std::hypot(pos.x - b.gapX, pos.z - b.gapZ) < kGapApproach + 0.5f)
            return {b.gapX - nx * kGapApproach, 0.f, b.gapZ - nz * kGapApproach};
        return {b.gapX + nx * kGapApproach, 0.f, b.gapZ + nz * kGapApproach};
    }
    return target;
}
}  // namespace

Autopilot::Autopilot(bm::World& world, Director& director, Economy& economy)
    : m_world(world), m_director(director), m_econ(economy), m_player(world.findObject("player")) {}

void Autopilot::update(float dt) {
    m_time += dt;
    if (m_econ.state().quest != m_quest) {
        if (m_quest >= 0) BM_LOG_INFO("autoplay: goal %d done in %.0fs (total %.0fs)", m_quest + 1, m_time - m_questStart, m_time);
        m_quest = m_econ.state().quest;
        m_questStart = m_time;
        if (!m_econ.currentQuest()) BM_LOG_INFO("autoplay: chain complete at %.0fs", m_time);
    }
    bm::GameObject* p = m_world.get(m_player);
    auto* pc = p ? p->getComponent<PlayerControllerComponent>() : nullptr;
    if (!pc) return;

    // Reeling: hold while the fish is above the middle of the catch zone (a player's simple strategy).
    if (m_director.fishPhase() == FishPhase::Reeling) {
        const FishingGame& g = m_director.fishingGame();
        m_director.setReelHeld(g.fish() > g.zoneBottom() + g.zoneSize() * 0.45f);
    }

    m_actTimer += dt;
    if (m_actTimer >= kActInterval) {
        m_actTimer = 0.f;
        act();
    }

    const bm::Vec3 pos = m_director.playerPos();
    bm::Vec3 target{};
    m_report += dt;
    if (m_report >= 30.f) {
        m_report = 0.f;
        const bool has = m_director.guide(target);
        BM_LOG_INFO("autoplay: t=%.0f goal %d at (%.1f,%.1f) guide %s (%.1f,%.1f) site '%s' hint '%s' bag %d/%d gold %d",
                    m_time, m_quest + 1, pos.x, pos.z, has ? "yes" : "no", target.x, target.z,
                    m_director.guideSite().c_str(), m_director.guideHint().c_str(), m_econ.bagUsed(), m_econ.bagCapacity(),
                    m_econ.count("gold"));
    }
    const bool arrived = !m_director.guide(target) ||
                         (!m_director.guideSite().empty() ? m_director.zoneBuilding() == m_director.guideSite()
                                                          : std::hypot(target.x - pos.x, target.z - pos.z) < kNodeStop);
    if (arrived) {
        pc->setOverride(true, {});
        m_stillTime = 0.f;
        m_lastPos = pos;
        return;
    }
    const bm::Vec3 next = route(m_director.barriers(), pos, target);
    float dx = next.x - pos.x, dz = next.z - pos.z;
    const float len = std::hypot(dx, dz);
    dx /= len;
    dz /= len;
    // Stuck behind a tree or wall: step sideways, alternating sides.
    m_stillTime = std::hypot(pos.x - m_lastPos.x, pos.z - m_lastPos.z) < 0.02f ? m_stillTime + dt : 0.f;
    m_lastPos = pos;
    if (m_stillTime > 0.6f) {
        // Walk around the obstacle on one side; only switch sides after several tries.
        m_sidestep = 1.4f;
        if (++m_stuckCount % 4 == 0) m_sideSign = -m_sideSign;
        m_stillTime = 0.f;
    }
    if (m_sidestep > 0.f) {
        m_sidestep -= dt;
        const float sx = -dz * m_sideSign, sz = dx * m_sideSign;
        dx = sx;
        dz = sz;
    }
    pc->setOverride(true, {dx, dz});  // Move maps x,y straight to world x,z
}

void Autopilot::act() {
    if (m_director.zoneBuilding() != m_director.guideSite()) return;  // only at the counter the guide sent us to
    switch (m_director.zoneKind()) {
        case ZoneKind::Market: {
            bool keptOnly = true;
            for (const auto& [item, n] : m_econ.state().bag) keptOnly = keptOnly && (n <= 0 || m_director.keeps(item));
            const bool full = m_econ.bagFree() <= 0;
            const auto bag = m_econ.state().bag;  // sell() edits the bag
            for (const auto& [item, n] : bag) {
                if (n > 0 && (!m_director.keeps(item) || (full && keptOnly))) m_director.sell(item);
            }
            break;
        }
        case ZoneKind::Workshop: {
            const QuestDef* q = m_econ.currentQuest();
            if (!q || q->type != QuestType::Upgrade) break;
            const UpgradeDef* cheapest = nullptr;
            int best = 1 << 30;
            for (const UpgradeDef& u : m_econ.content().upgrades) {
                if (!q->key.empty() && u.id != q->key) continue;
                const auto cost = m_econ.upgradeVisible(u.id) ? m_econ.upgradeCost(u.id) : std::nullopt;
                if (!cost || !m_econ.canAfford(*cost)) continue;
                const int gold = cost->count("gold") ? cost->at("gold") : 0;
                if (gold < best) {
                    best = gold;
                    cheapest = &u;
                }
            }
            if (cheapest) m_director.buyUpgrade(cheapest->id);
            break;
        }
        case ZoneKind::Orders: {
            const auto& orders = m_econ.state().orders;
            for (size_t i = 0; i < orders.size(); ++i) {
                if (!orders[i].item.empty() && m_econ.count(orders[i].item) >= orders[i].count) {
                    m_director.deliverOrder(i);
                    break;
                }
            }
            break;
        }
        case ZoneKind::Well: m_director.useWell(); break;
        case ZoneKind::Pier: m_director.castLine(); break;
        default: break;
    }
}

}  // namespace hv
