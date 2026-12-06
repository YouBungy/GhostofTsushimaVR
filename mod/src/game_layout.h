#pragma once

#include "game_builds.h"
#include "game_rvas.h"

namespace game_layout {
#ifdef GOTVR_GAME_MODULE
// All native constants, including the namespace-scope tables, select the same
// layout before initialization. A real game always takes its own PE stamp.
inline std::uint32_t processStamp() {
    auto *image = reinterpret_cast<const unsigned char *>(GetModuleHandleW(nullptr));
    if (!image) return 0;
    auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(image + dos->e_lfanew);
    return nt->Signature == IMAGE_NT_SIGNATURE ? nt->FileHeader.TimeDateStamp : 0;
}
inline bool initialLayout() {
    const auto stamp = processStamp();
    if (game_builds::find(stamp)) return stamp == game_builds::november2026.stamp;
#ifdef GOTVR_SELFTEST
    // A test runner can map either retail image without executing its entry point.
    wchar_t stampText[16]{};
    const auto n = GetEnvironmentVariableW(L"GOTVR_TEST_IMAGE_STAMP", stampText, 16);
    if (n && n < 16) return wcstoul(stampText, nullptr, 10) == game_builds::november2026.stamp;
#endif
    return false;
}
inline const bool updated = initialLayout();
#else
inline constexpr bool updated = false;
#endif

inline std::uint8_t guardByte(std::uint8_t june, std::uint8_t november) {
    return updated ? november : june;
}

template<std::uint32_t June>
inline constexpr std::uint32_t rva() {
    constexpr std::uint32_t november = currentRva(June);
    static_assert(november != 0, "Missing reviewed native address for this game version");
    return updated ? november : June;
}
}

#define GV_RVA(value) (::game_layout::rva<value>())
