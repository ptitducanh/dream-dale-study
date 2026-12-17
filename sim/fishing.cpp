#include "fishing.h"

#include <algorithm>
#include <cmath>

namespace hv {

namespace {
constexpr float kRise = 2.6f;      // zone acceleration while holding (track lengths per second squared)
constexpr float kSink = 2.2f;      // zone acceleration while not holding
constexpr float kMaxZoneVel = 1.3f;
constexpr float kFishSpeed = 0.42f;  // track lengths per second at difficulty 1
}  // namespace

void FishingGame::start(float zoneSize, float difficulty, uint64_t seed) {
    m_zoneSize = std::clamp(zoneSize, 0.1f, 0.8f);
    m_difficulty = std::max(0.2f, difficulty);
    m_rng = seed ? seed : 1;
    m_fish = 0.35f + 0.3f * random01();
    m_fishTarget = m_fish;
    m_dartTimer = 0.4f;
    m_zone = std::clamp(m_fish - m_zoneSize * 0.5f, 0.f, 1.f - m_zoneSize);  // starts on the fish: an easy first second
    m_zoneVel = 0.f;
    m_progress = kStartProgress;
    m_result = Result::Playing;
}

float FishingGame::random01() {
    m_rng ^= m_rng << 13;
    m_rng ^= m_rng >> 7;
    m_rng ^= m_rng << 17;
    return static_cast<float>((m_rng >> 40) & 0xFFFFFF) / static_cast<float>(0x1000000);
}

FishingGame::Result FishingGame::update(float dt, bool holding) {
    if (m_result != Result::Playing || !(dt > 0.f)) return m_result;
    dt = std::min(dt, 0.1f);
    // The fish picks a new spot now and then and swims there.
    m_dartTimer -= dt;
    if (m_dartTimer <= 0.f) {
        m_fishTarget = 0.05f + 0.9f * random01();
        m_dartTimer = (0.7f + 1.1f * random01()) / m_difficulty;
    }
    const float step = kFishSpeed * m_difficulty * dt;
    const float d = m_fishTarget - m_fish;
    m_fish += std::fabs(d) <= step ? d : (d > 0.f ? step : -step);
    // The zone rises while held and sinks when let go; it stops dead at either end.
    m_zoneVel = std::clamp(m_zoneVel + (holding ? kRise : -kSink) * dt, -kMaxZoneVel, kMaxZoneVel);
    m_zone += m_zoneVel * dt;
    if (m_zone < 0.f || m_zone > 1.f - m_zoneSize) {
        m_zone = std::clamp(m_zone, 0.f, 1.f - m_zoneSize);
        m_zoneVel = 0.f;
    }
    m_progress += (fishInZone() ? kFillRate : -kDrainRate) * dt;
    if (m_progress >= 1.f) {
        m_progress = 1.f;
        m_result = Result::Caught;
    } else if (m_progress <= 0.f) {
        m_progress = 0.f;
        m_result = Result::Lost;
    }
    return m_result;
}

}  // namespace hv
