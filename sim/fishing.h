#pragma once

// The fishing mini-game, as plain logic (no engine): a fish darts up and down a vertical track; the player keeps a
// catch zone over it by holding (the zone rises) and letting go (it sinks). Progress fills while the fish is inside
// the zone and drains while it is out: full is a catch, empty is a lost fish. About 4-8 seconds a round.
// Positions run 0 (bottom) to 1 (top). Deterministic for a seed, so tests and the autoplay bot can replay it.

#include <cstdint>

namespace hv {

class FishingGame {
public:
    enum class Result { Playing, Caught, Lost };

    // `zoneSize` is the catch zone's share of the track (the rod upgrade makes it bigger); `difficulty` scales how
    // fast and how often the fish darts.
    void start(float zoneSize, float difficulty, uint64_t seed);
    Result update(float dt, bool holding);

    float fish() const { return m_fish; }
    float zoneBottom() const { return m_zone; }
    float zoneSize() const { return m_zoneSize; }
    float progress() const { return m_progress; }
    bool fishInZone() const { return m_fish >= m_zone && m_fish <= m_zone + m_zoneSize; }
    Result result() const { return m_result; }

    static constexpr float kStartProgress = 0.3f;
    static constexpr float kFillRate = 0.26f;   // per second while the fish is in the zone
    static constexpr float kDrainRate = 0.16f;  // per second while it is out

private:
    float random01();

    float m_fish = 0.5f, m_fishTarget = 0.5f, m_dartTimer = 0.f;
    float m_zone = 0.f, m_zoneVel = 0.f, m_zoneSize = 0.3f;
    float m_progress = kStartProgress;
    float m_difficulty = 1.f;
    uint64_t m_rng = 1;
    Result m_result = Result::Playing;
};

}  // namespace hv
