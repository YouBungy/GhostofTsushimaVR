#pragma once
#include <cstdint>
#include <atomic>
#include <algorithm>
#include <cmath>

namespace contact_material {
enum class Kind : uint8_t { None, Wood, Ground, Metal, Generic, Stone };

constexpr unsigned materialCount = static_cast<unsigned>(Kind::Stone);
constexpr unsigned sampleCount = materialCount * 6;

inline float impactGain(float incomingMetresPerSecond, bool hand, float bladeLevel) {
    if (!std::isfinite(incomingMetresPerSecond) || !std::isfinite(bladeLevel)) return 0;
    // Scale the velocity into the surface. A rotating sword tip can exceed
    // 10 m/s even when the wrist barely moves. Reserve headroom for those hits.
    constexpr float quietThreshold = .18f;
    const float fullVolumeSpeed = hand ? 12.f : 16.f;
    const float speed = std::clamp((incomingMetresPerSecond - quietThreshold) /
                                   (fullVolumeSpeed - quietThreshold), 0.f, 1.f);
    const float level = speed * (2.f - speed);
    return level * (hand ? .44f : std::clamp(bladeLevel,0.f,1.f));
}
// One setting controls both audible-contact selection and the source voice.
inline std::atomic<float> bladeVolume{1.f};
inline float audibleGain(float speed,bool hand){
    return impactGain(speed,hand,bladeVolume.load(std::memory_order_relaxed));
}
inline unsigned sampleIndex(Kind kind, bool hand, unsigned variation, bool scabbard=false) {
    if (kind==Kind::None || unsigned(kind)>materialCount) return sampleCount;
    if (scabbard) return materialCount*4 + (unsigned(kind)-1u)*2u + (variation&1u);
    if (kind==Kind::Stone) return (hand ? 16u : 18u) + (variation & 1u);
    return (hand ? 0u : 8u) + (unsigned(kind)-1u)*2u + (variation & 1u);
}
inline Kind fromNative(int id, bool terrain) {
    switch (id) {
    case 5: case 7: return Kind::Wood; // bamboo, wood
    case 3: return Kind::Metal;
    case 2: case 12: case 23: return Kind::Stone; // stone, tile, river rock
    case 1: case 9: case 10: case 11: case 14: case 15:
    case 17: case 18: case 19: case 20: case 22: return Kind::Ground;
    case 6: case 21: return Kind::None; // water, puddle
    default: return (id <= 0 && terrain) ? Kind::Ground : Kind::Generic;
    }
}
}
