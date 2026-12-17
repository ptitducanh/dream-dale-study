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
#include "fishing.h"
#include "scene/component_registry.h"
#include "vfx/vfx_system.h"
#include "world/world.h"

namespace bm {
class AudioSystem;
}

namespace hv {

enum class ZoneKind { None, Site, Market, Processor, Worker, Workshop, Orders, Well, Pier };

// Fishing at a pier: idle, line in the water waiting for a bite, or the catch mini-game.
enum class FishPhase { Idle, Waiting, Reeling };

// A wall the player can only pass at one gap (river and bridge, ruins wall and gate). Used by the autoplay bot.
struct Barrier {
    float x0, z0, x1, z1;
    float gapX, gapZ;
};

// An area that stays closed (behind a hedge, river or wall) until `building` is built: the guide skips its nodes
// and chests. Rect in world x/z.
struct Region {
    std::string building;
    float x0, z0, x1, z1;
};

// A site waiting for payment, for the HUD's price label over it.
struct OpenSite {
    std::string id;
    bm::Vec3 anchor;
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
    // Scaffold sites within `range` of the player, nearest first.
    std::vector<OpenSite> openSites(float range) const;
    // Added to the follow camera's target: a short glance at an area that just opened, otherwise zero.
    bm::Vec3 cameraOffset() const;
    // True when `p` lies in an area whose opening building is not built yet.
    bool locked(bm::Vec3 p) const;

    // ---- actions from HUD buttons (feedback included) ----
    void sell(const std::string& item);
    void buyUpgrade(const std::string& id);
    void deliverOrder(size_t slot);
    void useWell();   // at a Boost building: starts the speed boost
    void castLine();  // at a Fishing building: starts a cast (bite, then the catch mini-game)

    // ---- fishing ----
    // Held input for the catch mini-game (touch anywhere, Space/E or the bot); set every frame before update().
    void setReelHeld(bool held) { m_reelHeld = held; }
    FishPhase fishPhase() const { return m_fishPhase; }
    const FishingGame& fishingGame() const { return m_fishGame; }

    void sound(const char* name, const bm::Vec3* at = nullptr);

private:
    struct BuildingVisual {
        float radius = 4.f;
        std::string partsJson;  // JSON array of scene objects, positions relative to the anchor
        std::vector<std::string> removes;
        bool hasLook = false;
        bm::Vec3 look{};  // where the camera glances when this building opens an area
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
    void removeUnlocked(const std::string& building, bool poof);
    void collectNodes();
    void updateFishing(float dt);
    void updateBoost(float dt);
    void endFishing();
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
    float walkDistance(bm::Vec3 from, bm::Vec3 to) const;  // around walls through their gap

    bm::World& m_world;
    const bm::ComponentRegistry& m_registry;
    bm::VfxSystem& m_vfx;
    bm::AudioSystem* m_audio;
    Economy& m_econ;

    std::map<std::string, BuildingVisual> m_visuals;
    std::string m_scaffoldJson;
    std::vector<Barrier> m_barriers;
    std::vector<Region> m_regions;
    bm::Vec3 m_lookAt{};
    float m_lookTime = 0.f;  // seconds left of the glance
    std::vector<Site> m_sites;
    std::vector<bm::ObjectHandle> m_nodes;
    std::vector<bm::ObjectHandle> m_chests;
    bool m_nodesDirty = true;

    bm::ObjectHandle m_player;
    bm::Vec3 m_playerPos{};
    ZoneKind m_zoneKind = ZoneKind::None;
    std::string m_zone;
    float m_transferTimer = 0.f;

    bm::ObjectHandle m_strikeTarget;
    float m_strikeTimer = 0.f;
    float m_bagFullCooldown = 0.f;

    bool m_hasGuide = false;
    bm::ObjectHandle m_guideNode;  // node the guide pointed at last frame (kept unless another is clearly closer)
    bm::Vec3 m_guide{};
    std::string m_guideHint;
    std::string m_guideSite;
    std::set<std::string> m_keep;
    bm::ObjectHandle m_marker;
    bm::VfxHandle m_markerFx;

    FishPhase m_fishPhase = FishPhase::Idle;
    FishingGame m_fishGame;
    std::string m_fishSite;
    float m_fishTimer = 0.f;
    bool m_reelHeld = false;
    uint64_t m_fishSeed = 0x51F15EEDull;
    bm::ObjectHandle m_bobber;
    bm::Vec3 m_bobberPos{};
    float m_trailTimer = 0.f;
    bool m_boostWasOn = false;

    std::vector<Popup> m_popups;
    std::vector<std::string> m_toasts;
    std::vector<std::string> m_banners;
};

}  // namespace hv
