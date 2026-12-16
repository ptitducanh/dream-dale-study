#include "world_components.h"

#include <algorithm>
#include <cmath>

#include "anim/animator_component.h"
#include "collision/character_controller_component.h"
#include "world/world.h"

namespace hv {

namespace {

bm::Vec3 mul(bm::Vec3 a, bm::Vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }

bm::Vec3 lerp3(bm::Vec3 a, bm::Vec3 b, float t) { return a + (b - a) * t; }

void faceToward(bm::World& world, bm::TransformHandle t, bm::Vec3 dir) {
    if (dir.x == 0.f && dir.z == 0.f) return;
    world.transforms().setLocalRotation(t, bm::quatFromEulerDegrees({0.f, std::atan2(dir.x, dir.z) * (180.f / bm::kPi), 0.f}));
}

}  // namespace

// ---------------------------------------------------------------- ResourceNode

void ResourceNodeComponent::onStart() {
    if (bm::GameObject* self = world()->get(owner())) m_base = world()->transforms().localScale(self->transform());
}

void ResourceNodeComponent::onUpdate(float dt) {
    bm::GameObject* self = world()->get(owner());
    if (!self) return;
    // Spent: the depleted size, growing back over the last third of the regrow time so the return is visible.
    bm::Vec3 factor{1, 1, 1};
    if (spent()) {
        const float grown = regrowTotal > 0.f ? 1.f - regrowLeft / regrowTotal : 1.f;
        const float t = std::clamp((grown - 0.66f) / 0.34f, 0.f, 1.f);
        factor = lerp3(m_depleted, {1, 1, 1}, t * t);
    }
    if (m_punch > 0.f) {
        m_punch = std::max(0.f, m_punch - dt * 6.f);
        const float s = 1.f + 0.12f * std::sin(m_punch * bm::kPi);
        factor = mul(factor, {s, 2.f - s, s});
    }
    world()->transforms().setLocalScale(self->transform(), mul(m_base, factor));
}

// ---------------------------------------------------------------- WorkerNpc

void WorkerNpcComponent::onStart() {
    if (bm::GameObject* self = world()->get(owner())) {
        m_home = world()->transforms().localPosition(self->transform());
        m_work = m_home + bm::Vec3{m_workOffset.x, 0.f, m_workOffset.y};
    }
}

void WorkerNpcComponent::onUpdate(float dt) {
    bm::GameObject* self = world()->get(owner());
    if (!self) return;
    auto* anim = self->getComponent<bm::AnimatorComponent>();
    bm::TransformSystem& ts = world()->transforms();
    const bm::TransformHandle t = self->transform();
    constexpr float kSpeed = 1.6f;
    float speed = 0.f;
    bool working = false;
    auto walk = [&](bm::Vec3 to, Phase next, float nextTime) {
        const bm::Vec3 pos = ts.localPosition(t);
        bm::Vec3 d = to - pos;
        d.y = 0.f;
        const float len = bm::length(d);
        if (len < 0.05f) {
            m_phase = next;
            m_timer = nextTime;
            return;
        }
        const float stepLen = std::min(len, kSpeed * dt);
        ts.setLocalPosition(t, pos + d * (stepLen / len));
        faceToward(*world(), t, d);
        speed = kSpeed;
    };
    switch (m_phase) {
        case Phase::Out: walk(m_work, Phase::Work, 3.5f); break;
        case Phase::Back: walk(m_home, Phase::Rest, 2.f); break;
        case Phase::Work:
        case Phase::Rest:
            working = m_phase == Phase::Work;
            m_timer -= dt;
            if (m_timer <= 0.f) m_phase = m_phase == Phase::Work ? Phase::Back : Phase::Out;
            break;
    }
    if (anim) {
        anim->setFloat("speed", speed);
        anim->setFloat("work", working ? 1.f : 0.f);
    }
}

// ---------------------------------------------------------------- PlayerController

void PlayerControllerComponent::onUpdate(float /*dt*/) {
    bm::GameObject* self = world()->get(owner());
    if (!self) return;
    const bm::Vec2 move = m_override ? m_overrideMove : m_input.axis2(m_move);
    const bm::Vec3 velocity{move.x * m_speed, 0.f, move.y * m_speed};
    auto* controller = self->getComponent<bm::CharacterControllerComponent>();
    if (controller) controller->setVelocity(velocity);
    if (auto* anim = self->getComponent<bm::AnimatorComponent>()) {
        anim->setFloat("speed", controller ? controller->horizontalSpeed() : bm::length(velocity));
    }
    faceToward(*world(), self->transform(), velocity);
}

// ---------------------------------------------------------------- registry

void registerHearthvaleComponents(bm::ComponentRegistry& registry, const bm::Input& input) {
    registry.add("ResourceNode", [](bm::GameObject& o, const bm::ComponentParams& p) {
        o.addComponent<ResourceNodeComponent>(p.getString("kind", "tree"), p.getVec3("depletedScale", {0.3f, 0.3f, 0.3f}));
        return true;
    });
    registry.add("Chest", [](bm::GameObject& o, const bm::ComponentParams&) {
        o.addComponent<ChestComponent>();
        return true;
    });
    registry.add("WorkerNpc", [](bm::GameObject& o, const bm::ComponentParams& p) {
        const bm::Vec3 work = p.getVec3("work", {3.f, 0.f, 0.f});  // [x, ignored, z]
        o.addComponent<WorkerNpcComponent>(bm::Vec2{work.x, work.z});
        return true;
    });
    registry.add("PlayerController", [&input](bm::GameObject& o, const bm::ComponentParams& p) {
        o.addComponent<PlayerControllerComponent>(input, p.getFloat("speed", 4.5f));
        return true;
    });
}

}  // namespace hv
