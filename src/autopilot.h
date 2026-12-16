#pragma once

// --autoplay: a test bot that plays the way the guide tells a player to. It walks toward Director::guide, and at a
// counter presses what a player would press (sell spare goods, buy the cheapest upgrade, fill an order). It proves
// the quest chain can be finished with the shipped content and logs how long each goal took.

#include "director.h"

namespace hv {

class PlayerControllerComponent;

class Autopilot {
public:
    Autopilot(bm::World& world, Director& director, Economy& economy);
    void update(float dt);

private:
    void act();

    bm::World& m_world;
    Director& m_director;
    Economy& m_econ;
    bm::ObjectHandle m_player;
    float m_time = 0.f;
    float m_questStart = 0.f;
    int m_quest = -1;
    float m_actTimer = 0.f;
    float m_report = 0.f;
    // Unsticking: when the player has not moved for a while, sidestep for a moment.
    bm::Vec3 m_lastPos{};
    float m_stillTime = 0.f;
    float m_sidestep = 0.f;
    float m_sideSign = 1.f;
    int m_stuckCount = 0;
};

}  // namespace hv
