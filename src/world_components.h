#pragma once

// Scene components of Hearthvale. They hold per-object visual state only; every rule (yields, costs, timers that
// matter to the economy) lives in hv::Economy, and the Director decides when these components act.

#include <string>

#include "core/math.h"
#include "input/input.h"
#include "scene/component_registry.h"
#include "vfx/vfx_system.h"
#include "world/component.h"

namespace hv {

// A tree, rock or field the player harvests by standing next to it. Scene param `kind` names a content node;
// `depletedScale` is the scale factor while spent (default a sapling-sized 0.3).
class ResourceNodeComponent : public bm::Component {
public:
    ResourceNodeComponent(std::string kind, bm::Vec3 depletedScale) : m_kind(std::move(kind)), m_depleted(depletedScale) {}

    void onStart() override;
    void onUpdate(float dt) override;

    const std::string& kind() const { return m_kind; }
    // Economy-facing state, written by the Director. charges < 0: not initialised yet.
    int charges = -1;
    float regrowLeft = 0.f;
    float regrowTotal = 1.f;
    bool golden = false;
    bm::VfxHandle glint;

    bool spent() const { return charges == 0; }
    void punch() { m_punch = 1.f; }  // a strike landed: a short squash

private:
    std::string m_kind;
    bm::Vec3 m_depleted;
    bm::Vec3 m_base{1, 1, 1};
    float m_punch = 0.f;
};

// A treasure chest in the ruins: opened by walking up to it, closes and refills after the content's respawn time.
class ChestComponent : public bm::Component {
public:
    bool open = false;
    float respawnLeft = 0.f;
};

// A villager that walks from its spot to a work point (offset `work` [x, z] from where it starts), works there,
// walks back and rests: shows that a worker building is producing. Cosmetic: the economy runs the numbers.
class WorkerNpcComponent : public bm::Component {
public:
    explicit WorkerNpcComponent(bm::Vec2 work) : m_workOffset(work) {}
    void onStart() override;
    void onUpdate(float dt) override;

private:
    enum class Phase { Out, Work, Back, Rest };
    bm::Vec3 m_home{}, m_work{};
    bm::Vec2 m_workOffset;
    Phase m_phase = Phase::Rest;
    float m_timer = 1.f;
};

// Walks the owner from the "Move" action (WASD, arrows, gamepad stick, touch stick) through its CharacterController
// and turns it to face the movement. Speed comes from the economy (boots upgrade) through setSpeed.
class PlayerControllerComponent : public bm::Component {
public:
    PlayerControllerComponent(const bm::Input& input, float speed) : m_input(input), m_move(input.find("Move")), m_speed(speed) {}
    void onUpdate(float dt) override;
    void setSpeed(float speed) { m_speed = speed; }
    // Test autopilot: replaces the Move action while set.
    void setOverride(bool on, bm::Vec2 move = {}) {
        m_override = on;
        m_overrideMove = move;
    }
    float speed() const { return m_speed; }
    // Holds the player still (fishing): movement input is ignored while set.
    void setFrozen(bool frozen) { m_frozen = frozen; }

private:
    const bm::Input& m_input;
    bm::ActionId m_move;
    float m_speed;
    bool m_override = false;
    bm::Vec2 m_overrideMove{};
    bool m_frozen = false;
};

void registerHearthvaleComponents(bm::ComponentRegistry& registry, const bm::Input& input);

}  // namespace hv
