#pragma once

#include <cstdint>

namespace game_builds {
struct Profile {
    std::uint32_t stamp;
    const char *version;
    const char *sha256;
};

inline constexpr Profile june2026{1782230973u, "1053.9.0623.1807",
    "ed0931b6f6d3ca3874baf39ebc16d95ff0e93296891182f96c3a790da7109f63"};
inline constexpr Profile november2026{1794302536u, "1053.9.1110.1020",
    "4181189da80a4761c1c07614f3f0a3b5b2545f93e9557fec6bb086e6465b9680"};

inline constexpr const Profile *find(std::uint32_t stamp) {
    return stamp == june2026.stamp ? &june2026 :
           stamp == november2026.stamp ? &november2026 : nullptr;
}

// Format 5 stores the native hit-message vtable as a June RVA. Its constructor
// and method table were matched in both executables. Keep existing captures
// portable, including records bundled with the mod or saved by an older build.
inline constexpr std::uint32_t juneHitRecord = 0x11F3B40;
inline constexpr std::uint32_t novemberHitRecord = 0x1205B60;
inline constexpr std::uint32_t hitRecordVtable(std::uint32_t saved, std::uint32_t savedStamp,
                                               std::uint32_t activeStamp) {
    if (!find(savedStamp) || !find(activeStamp)) return 0;
    if (savedStamp == activeStamp) return saved;
    if (savedStamp == june2026.stamp && saved == juneHitRecord) return novemberHitRecord;
    if (savedStamp == november2026.stamp && saved == novemberHitRecord) return juneHitRecord;
    return 0;
}
}
