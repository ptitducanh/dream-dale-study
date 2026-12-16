#pragma once

// Connects the economy to the scene. Each frame it reads where the player stands and turns that into economy
// transactions (harvest a node, pay into a site, load or empty a station, open a chest), then shows the result:
// building parts appear, nodes shrink and regrow, popups, sounds and effects. Content and the scene decide what is
// where; this class holds no numbers of its own beyond feel (reach, transfer pacing).

#include <map>
#include <set>
#include <string>
#include <vector>

#include "core/math.h"
#include "economy.h"
#include "scene/component_registry.h"
#include "vfx/vfx_system.h"
#include "world/world.h"

namespace bm {
class AudioSystem;
}

namespace hv {

enum class ZoneKind { None, Site, Market, Processor, Worker, Workshop, Orders };

// A wall the player can only pass at one gap (river and bridge, ruins wall and gate). Used by the autoplay bot.
struct Barrier {
    float x0, z0, x1, z1;
    float gapX, gapZ;
};

struct Popup {
    bm::Vec3 pos;
    std::string text;
    std::string style;  // HUD class: "good", "gem", "spend"
    float age = 0.f;
};

class Director {
public:
    Director(bm::World& world, const bm::ComponentRegistry& registry, bm::VfxSystem& vfx, bm::AudioSystem* audio,
             Economy& economy);

    // assets/data/visuals.json: zone radius, scaffold and built parts per building. False (logged) on a bad file.
    bool loadVisuals(const std::string& relPath);
    // After the scene has loaded: shows every site in its saved state, removes what built unlocks removed.
    void start();
    void update(float dt);

    // ---- read by the HUD ----
    ZoneKind zoneKind() const { return m_zoneKind; }
    const std::string& zoneBuilding() const { return m_zone; }
    bool guide(bm::Vec3& target) const;
    const std::string& guideHint() const { return m_guideHint; }
    const std::string& guideSite() const { return m_guideSite; }   // site the guide points at, or empty
    bool keeps(const std::string& item) const { return m_keep.count(item) > 0; }  // the current goal needs it
    const std::vector<Popup>& popups() const { return m_popups; }
    std::vector<std::string> takeToasts();
    std::vector<std::string> takeBanners();
    bm::Vec3 playerPos() const { return m_playerPos; }
    const std::vector<Barrier>& barriers() const { return m_barriers; }

    // ---- actions from HUD buttons (feedback included) ----
    void sell(const std::string& item);
    void buyUpgrade(const std::string& id);
    void deliverOrder(size_t slot);

    void sound(const char* name, const bm::Vec3* at = nullptr);

private:
    struct BuildingVisual {
        float radius = 4.f;
        std::string partsJson;  // JSON array of scene objects, positions relative to the anchor
        std::vector<std::string> removes;
    };
    enum class Shown { Nothing, Scaffold, Built };
    struct Site {
        std::string id;
        bm::Vec3 anchor{};
        Shown shown = Shown::Nothing;
        std::vector<bm::ObjectHandle> objects;
    };

    void syncSites(bool celebrate);
    void spawnParts(Site& site, const std::string& partsJson, const char* tag);
    void removeUnlocked(const std::string& building);
    void collectNodes();
    void updateNodes(float dt);
    void updateZone(float dt);
    void updateHarvest(float dt);
    void updateChests(float dt);
    void handleEvents();
    void updateGuide();
    void popup(bm::Vec3 at, std::string text, const char* style = "good");
    void toast(std::string text);
    std::string itemName(const std::string& id) const;
    float reach(const std::string& kind) const;

    bm::World& m_world;
    const bm::ComponentRegistry& m_registry;
    bm::VfxSystem& m_vfx;
    bm::AudioSystem* m_audio;
    Economy& m_econ;

    std::map<std::string, BuildingVisual> m_visuals;
    std::string m_scaffoldJson;
    std::vector<Barrier> m_barriers;
    std::vector<Site> m_sites;
    std::vector<bm::ObjectHandle> m_nodes;
    std::vector<bm::ObjectHandle> m_chests;
    bool m_nodesDirty = true;

    bm::ObjectHandle m_player;
    bm::Vec3 m_playerPos{};
    ZoneKind m_zoneKind = ZoneKind::None;
    std::string m_zone;
    float m_transferTimer = 0.f;
    float m_soundThrottle = 0.f;

    bm::ObjectHandle m_strikeTarget;
    float m_strikeTimer = 0.f;
    float m_bagFullCooldown = 0.f;

    bool m_hasGuide = false;
    bm::Vec3 m_guide{};
    std::string m_guideHint;
    std::string m_guideSite;
    std::set<std::string> m_keep;
    bm::ObjectHandle m_marker;
    bm::VfxHandle m_markerFx;

    std::vector<Popup> m_popups;
    std::vector<std::string> m_toasts;
    std::vector<std::string> m_banners;
};

}  // namespace hv
