#pragma once

// The in-game HUD over RmlUi: wallet and bag, the tracked goal, the guide arrow, world popups, and one context panel
// for whatever the player stands at (site costs, market, station, workshop, orders). Every button is tappable, so
// the same HUD serves mouse and touch.

#include <array>
#include <memory>
#include <string>

#include "core/math.h"
#include "director.h"
#include "input/input.h"

namespace bm {
class RenderDevice;
class RmlRenderer;
class GameUi;
}  // namespace bm

namespace hv {

class Hud {
public:
    // nullptr (logged) when the UI cannot load; the game then runs without a HUD.
    static std::unique_ptr<Hud> create(bm::RenderDevice& device);
    ~Hud();

    void showAway(const std::string& text);

    // Pointer in, layout, button actions, draw. `confirm` presses the panel's first enabled button (E, Enter, Space).
    void frame(Director& director, Economy& economy, const bm::Mat4& viewProj, int width, int height, float dpRatio,
               const bm::PointerState& pointer, bool pointerTaken, bool confirm, float dt);

    bool wantsPointer() const;

private:
    Hud(std::unique_ptr<bm::RmlRenderer> renderer, std::unique_ptr<bm::GameUi> ui);

    void updateWallet(const Economy& e);
    void updateQuest(const Director& d, const Economy& e);
    void updatePanel(const Director& d, const Economy& e);
    void updateArrow(const Director& d, const bm::Mat4& viewProj, int w, int h, float dp);
    void updatePopups(const Director& d, const bm::Mat4& viewProj, int w, int h);
    void updateSiteLabels(const Director& d, const Economy& e, const bm::Mat4& viewProj, int w, int h);
    void updateMessages(Director& d, float dt);
    void updateFishing(const Director& d, const Economy& e);
    void act(Director& d, const std::string& clicked);
    void setRow(int i, const std::string& label, const std::string& value, const std::string& button, bool enabled,
                const std::string& key, bool done = false);

    std::unique_ptr<bm::RmlRenderer> m_renderer;  // outlives m_ui (declared first)
    std::unique_ptr<bm::GameUi> m_ui;
    ZoneKind m_panelKind = ZoneKind::None;
    std::array<std::string, 6> m_rowKey;
    std::array<bool, 6> m_rowEnabled{};
    std::string m_toast, m_banner;
    float m_toastTime = 0.f, m_bannerTime = 0.f;
    bool m_awayOpen = false;
};

}  // namespace hv
