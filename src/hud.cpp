#include "hud.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/log.h"
#include "gameui/game_ui.h"
#include "gameui/render/rml_diligent.h"

namespace hv {

namespace {

constexpr int kRows = 6;
constexpr int kPopups = 12;

std::string fmt(const char* f, double a) {
    char buf[64];
    std::snprintf(buf, sizeof buf, f, a);
    return buf;
}

std::string rowId(int i, const char* part) { return "row_" + std::to_string(i) + part; }

std::string itemName(const Economy& e, const std::string& id) {
    const ItemDef* d = e.content().item(id);
    return d ? d->name : id;
}

std::string costText(const Bag& cost) {
    std::string s;
    for (const auto& [id, n] : cost) {
        if (!s.empty()) s += " + ";
        s += std::to_string(n) + (id == "gold" ? "g" : (id == "gems" ? " gem" : " " + id));
    }
    return s;
}

// World point to window pixels (y down). False behind the camera.
bool project(const bm::Mat4& vp, bm::Vec3 p, int w, int h, float& x, float& y) {
    const float cx = p.x * vp.m[0][0] + p.y * vp.m[1][0] + p.z * vp.m[2][0] + vp.m[3][0];
    const float cy = p.x * vp.m[0][1] + p.y * vp.m[1][1] + p.z * vp.m[2][1] + vp.m[3][1];
    const float cw = p.x * vp.m[0][3] + p.y * vp.m[1][3] + p.z * vp.m[2][3] + vp.m[3][3];
    if (cw <= 0.01f) return false;
    x = (cx / cw * 0.5f + 0.5f) * static_cast<float>(w);
    y = (1.f - (cy / cw * 0.5f + 0.5f)) * static_cast<float>(h);
    return true;
}

}  // namespace

std::unique_ptr<Hud> Hud::create(bm::RenderDevice& device) {
    auto renderer = bm::createRmlRenderer(device);
    if (!renderer) return nullptr;
    auto ui = bm::GameUi::create(*renderer);
    if (!ui || !ui->loadFont("ui/fonts/LatoLatin-Regular.ttf") || !ui->loadFont("ui/fonts/LatoLatin-Bold.ttf") ||
        !ui->loadDocument("ui/hud.rml")) {
        BM_LOG_ERROR("hud: unavailable, running without it");
        return nullptr;
    }
    BM_LOG_INFO("hud: loaded ui/hud.rml");
    return std::unique_ptr<Hud>(new Hud(std::move(renderer), std::move(ui)));
}

Hud::Hud(std::unique_ptr<bm::RmlRenderer> renderer, std::unique_ptr<bm::GameUi> ui)
    : m_renderer(std::move(renderer)), m_ui(std::move(ui)) {}

Hud::~Hud() {
    m_ui.reset();  // before its renderer
    m_renderer.reset();
}

bool Hud::wantsPointer() const { return m_ui->wantsPointer(); }

void Hud::showAway(const std::string& text) {
    m_ui->setText("away_text", text);
    m_ui->setVisible("away", true);
    m_awayOpen = true;
}

void Hud::setRow(int i, const std::string& label, const std::string& value, const std::string& button, bool enabled,
                 const std::string& key, bool done) {
    m_ui->setVisible(rowId(i, ""), true);
    m_ui->setText(rowId(i, "_label"), label);
    m_ui->setText(rowId(i, "_value"), value);
    m_ui->setText(rowId(i, "_btn"), button);
    m_ui->setClass(rowId(i, "_btn"), "hide", button.empty());
    m_ui->setClass(rowId(i, "_btn"), "off", !enabled);
    m_ui->setClass(rowId(i, ""), "done", done);
    m_rowKey[static_cast<size_t>(i)] = key;
    m_rowEnabled[static_cast<size_t>(i)] = enabled && !button.empty();
}

void Hud::updateWallet(const Economy& e) {
    m_ui->setText("gold", std::to_string(e.count("gold")));
    m_ui->setText("gems", std::to_string(e.count("gems")));
    const int used = e.bagUsed(), cap = e.bagCapacity();
    m_ui->setAttribute("bag_bar", "value", fmt("%.3f", cap > 0 ? static_cast<double>(used) / cap : 0.0));
    m_ui->setClass("bag_bar", "full", used >= cap);
    m_ui->setText("bag_text", std::to_string(used) + "/" + std::to_string(cap));
    std::string items;
    for (const auto& [id, n] : e.state().bag) {
        if (!items.empty()) items += "  ";
        items += itemName(e, id) + " " + std::to_string(n);
    }
    m_ui->setText("bag_items", items.empty() ? "empty" : items);
}

void Hud::updateQuest(const Director& d, const Economy& e) {
    if (const QuestDef* q = e.currentQuest()) {
        const int have = e.questProgress();
        m_ui->setText("quest_title", "GOAL " + std::to_string(e.state().quest + 1) + "/" + std::to_string(e.content().quests.size()));
        m_ui->setText("quest_text", q->text);
        m_ui->setAttribute("quest_bar", "value", fmt("%.3f", static_cast<double>(have) / q->count));
        m_ui->setText("quest_count", std::to_string(have) + "/" + std::to_string(q->count));
    } else {
        m_ui->setText("quest_title", "VILLAGE RESTORED");
        m_ui->setText("quest_text", "Fill orders, find treasure, upgrade");
        m_ui->setAttribute("quest_bar", "value", "1.000");
        m_ui->setText("quest_count", std::to_string(e.state().ordersFilled) + " orders");
    }
    m_ui->setText("guide_hint", d.guideHint());
}

void Hud::updatePanel(const Director& d, const Economy& e) {
    const ZoneKind kind = d.zoneKind();
    m_ui->setVisible("panel", kind != ZoneKind::None && !m_awayOpen);
    m_panelKind = kind;
    int row = 0;
    const std::string& bid = d.zoneBuilding();
    const BuildingDef* b = e.content().building(bid);
    switch (kind) {
        case ZoneKind::None: break;
        case ZoneKind::Site: {
            m_ui->setText("panel_title", "Build: " + b->name);
            m_ui->setText("panel_sub", b->desc + " Stand here to pay.");
            const Bag left = e.remaining(bid);
            for (const auto& [id, n] : b->cost) {
                if (row >= kRows) break;
                const auto it = left.find(id);
                const int still = it == left.end() ? 0 : it->second;
                setRow(row++, itemName(e, id) + "  (have " + std::to_string(e.count(id)) + ")",
                       std::to_string(n - still) + " / " + std::to_string(n), "", false, "", still == 0);
            }
            break;
        }
        case ZoneKind::Market: {
            m_ui->setText("panel_title", b->name);
            m_ui->setText("panel_sub", "Tap to sell. Keep what the next build needs!");
            for (const auto& [id, n] : e.state().bag) {
                const ItemDef* item = e.content().item(id);
                if (row >= kRows || !item || item->price <= 0) continue;
                setRow(row++, item->name + " x" + std::to_string(n), std::to_string(n * item->price) + " gold", "Sell", true, id);
            }
            if (row == 0) setRow(row++, "Nothing to sell", "", "", false, "");
            break;
        }
        case ZoneKind::Processor: {
            const RecipeDef* r = e.content().recipe(b->recipe);
            const ProcessorState* p = e.processor(bid);
            std::string recipe;
            for (const auto& [id, n] : r->in) recipe += (recipe.empty() ? "" : " + ") + std::to_string(n) + " " + itemName(e, id);
            recipe += " -> " + std::to_string(r->out.begin()->second) + " " + itemName(e, r->out.begin()->first);
            m_ui->setText("panel_title", b->name);
            m_ui->setText("panel_sub", recipe + " (" + fmt("%.0f", r->seconds) + "s). Loads and empties by itself.");
            int held = 0;
            for (const auto& [id, n] : p->input) held += n;
            setRow(row++, "Loaded", std::to_string(held) + "/" + std::to_string(r->inputCap), "", false, "");
            const std::string work = p->running ? fmt("%.1fs left", r->seconds - p->progress)
                                                : (p->output >= r->outputCap ? "full: collect" : "needs input");
            setRow(row++, "Working", work, "", false, "", p->running);
            setRow(row++, "Ready", std::to_string(p->output) + "/" + std::to_string(r->outputCap), "", false, "", p->output > 0);
            break;
        }
        case ZoneKind::Worker: {
            const WorkerState* w = e.worker(bid);
            m_ui->setText("panel_title", b->name);
            m_ui->setText("panel_sub", b->desc);
            setRow(row++, "Stock", std::to_string(w->stock) + "/" + std::to_string(b->worker.capacity) + " " + itemName(e, b->worker.item),
                   "", false, "", w->stock > 0);
            const float speed = e.stat("workerSpeed");
            setRow(row++, "Next delivery",
                   w->stock >= b->worker.capacity ? "full: collect!" : fmt("in %.0fs", (b->worker.interval - w->timer) / speed), "", false, "");
            break;
        }
        case ZoneKind::Workshop: {
            m_ui->setText("panel_title", b->name);
            m_ui->setText("panel_sub", "Upgrades last forever.");
            for (const UpgradeDef& u : e.content().upgrades) {
                if (row >= kRows || !e.upgradeVisible(u.id)) continue;
                const int lv = e.upgradeLevel(u.id);
                const auto cost = e.upgradeCost(u.id);
                const float now = e.stat(u.stat);
                const std::string value = cost ? fmt("%g", now) + " -> " + fmt("%g", u.values[static_cast<size_t>(lv)]) : fmt("%g", now);
                setRow(row++, u.name + " Lv" + std::to_string(lv), value, cost ? costText(*cost) : "MAX",
                       cost && e.canAfford(*cost), u.id, !cost);
            }
            break;
        }
        case ZoneKind::Orders: {
            m_ui->setText("panel_title", b->name);
            m_ui->setText("panel_sub", "Villagers pay more than the market.");
            const auto& orders = e.state().orders;
            for (size_t i = 0; i < orders.size() && row < kRows; ++i) {
                const Order& o = orders[i];
                if (o.item.empty()) {
                    setRow(row++, "New order soon", fmt("%.0fs", e.state().orderCooldown), "", false, "");
                    continue;
                }
                const int have = e.count(o.item);
                setRow(row++, itemName(e, o.item) + " x" + std::to_string(o.count) + " (have " + std::to_string(have) + ")",
                       "+" + std::to_string(o.gold) + "g" + (o.gems ? " +gem" : ""), "Deliver", have >= o.count, std::to_string(i));
            }
            break;
        }
    }
    for (int i = row; i < kRows; ++i) {
        m_ui->setVisible(rowId(i, ""), false);
        m_rowEnabled[static_cast<size_t>(i)] = false;
    }
}

void Hud::updateArrow(const Director& d, const bm::Mat4& vp, int w, int h, float dp) {
    bm::Vec3 target;
    const bool has = d.guide(target);
    const float dx0 = target.x - d.playerPos().x, dz0 = target.z - d.playerPos().z;
    if (!has || std::hypot(dx0, dz0) < 3.f) {
        m_ui->setVisible("guide_arrow", false);
        return;
    }
    float x = 0.f, y = 0.f;
    const bool inFront = project(vp, target + bm::Vec3{0, 3.2f, 0}, w, h, x, y);
    const float margin = 40.f * dp;
    float angle = 180.f;  // the image points up: on screen it points down at the target
    if (!inFront || x < margin || x > static_cast<float>(w) - margin || y < margin || y > static_cast<float>(h) - margin) {
        // Off screen: pin to the edge, pointing from the screen centre toward the target.
        const float cx = static_cast<float>(w) * 0.5f, cy = static_cast<float>(h) * 0.5f;
        float vx = x - cx, vy = y - cy;
        if (!inFront) {
            vx = -vx;
            vy = -vy;
        }
        const float len = std::max(1.f, std::hypot(vx, vy));
        vx /= len;
        vy /= len;
        const float sx = (cx - margin) / std::max(0.001f, std::fabs(vx));
        const float sy = (cy - margin) / std::max(0.001f, std::fabs(vy));
        const float s = std::min(sx, sy);
        x = cx + vx * s;
        y = cy + vy * s;
        angle = std::atan2(vx, -vy) * (180.f / bm::kPi);
    }
    const float half = 17.f * dp;
    char buf[160];
    std::snprintf(buf, sizeof buf, "left: %.0fpx; top: %.0fpx; transform: rotate(%.0fdeg);", static_cast<double>(x - half),
                  static_cast<double>(y - half), static_cast<double>(angle));
    m_ui->setAttribute("guide_arrow", "style", buf);
    m_ui->setVisible("guide_arrow", true);
}

void Hud::updatePopups(const Director& d, const bm::Mat4& vp, int w, int h) {
    const auto& pops = d.popups();
    for (int i = 0; i < kPopups; ++i) {
        const std::string id = "pop_" + std::to_string(i);
        float x = 0.f, y = 0.f;
        if (i >= static_cast<int>(pops.size()) ||
            !project(vp, pops[static_cast<size_t>(i)].pos + bm::Vec3{0, pops[static_cast<size_t>(i)].age * 1.3f, 0}, w, h, x, y)) {
            m_ui->setVisible(id, false);
            continue;
        }
        const Popup& p = pops[static_cast<size_t>(i)];
        char buf[128];
        std::snprintf(buf, sizeof buf, "left: %.0fpx; top: %.0fpx; opacity: %.2f;", static_cast<double>(x), static_cast<double>(y),
                      static_cast<double>(std::clamp(1.6f - p.age * 1.2f, 0.f, 1.f)));
        m_ui->setAttribute(id, "style", buf);
        m_ui->setText(id, p.text);
        m_ui->setClass(id, "good", p.style == "good");
        m_ui->setClass(id, "gem", p.style == "gem");
        m_ui->setClass(id, "spend", p.style == "spend");
        m_ui->setVisible(id, true);
    }
}

void Hud::updateMessages(Director& d, float dt) {
    for (std::string& t : d.takeToasts()) {
        m_toast = std::move(t);
        m_toastTime = 2.8f;
    }
    for (std::string& t : d.takeBanners()) {
        m_banner = std::move(t);
        m_bannerTime = 2.4f;
    }
    m_toastTime -= dt;
    m_bannerTime -= dt;
    m_ui->setText("toast", m_toast);
    m_ui->setVisible("toast", m_toastTime > 0.f);
    m_ui->setText("banner", m_banner);
    m_ui->setVisible("banner", m_bannerTime > 0.f);
}

void Hud::act(Director& d, const std::string& clicked) {
    if (clicked == "away_ok") {
        m_awayOpen = false;
        m_ui->setVisible("away", false);
        d.sound("coin");
        return;
    }
    for (int i = 0; i < kRows; ++i) {
        if (clicked != rowId(i, "_btn") || !m_rowEnabled[static_cast<size_t>(i)]) continue;
        const std::string& key = m_rowKey[static_cast<size_t>(i)];
        switch (m_panelKind) {
            case ZoneKind::Market: d.sell(key); break;
            case ZoneKind::Workshop: d.buyUpgrade(key); break;
            case ZoneKind::Orders: d.deliverOrder(static_cast<size_t>(std::stoul(key))); break;
            default: break;
        }
    }
}

void Hud::frame(Director& director, Economy& economy, const bm::Mat4& viewProj, int width, int height, float dpRatio,
                const bm::PointerState& pointer, bool pointerTaken, bool confirm, float dt) {
    updateWallet(economy);
    updateQuest(director, economy);
    updatePanel(director, economy);
    updateArrow(director, viewProj, width, height, dpRatio);
    updatePopups(director, viewProj, width, height);
    updateMessages(director, dt);
    m_ui->processPointer(pointer.x * static_cast<float>(width), pointer.y * static_cast<float>(height), pointer.down && !pointerTaken);
    m_ui->update(width, height, dpRatio);
    const auto clicks = m_ui->clicks();
    std::vector<std::string> clicked(clicks.begin(), clicks.end());  // act() may change the document
    for (const std::string& id : clicked) act(director, id);
    if (confirm) {
        if (m_awayOpen) {
            act(director, "away_ok");
        } else {
            for (int i = 0; i < kRows; ++i) {
                if (m_rowEnabled[static_cast<size_t>(i)]) {
                    act(director, rowId(i, "_btn"));
                    break;
                }
            }
        }
    }
    m_ui->render();
    m_renderer->endFrame();
}

}  // namespace hv
