#pragma once

#include "game_layout.h"
#include <cstring>

namespace duel_pouch {
// The script property duelactive (ff87072be36c05b6) returns a managed pointer,
// not a combat-mode enum. The duel lifecycle registers and clears it on entry
// and exit (+8A9849/+8A97D6 in 1053.9.1110.1020). Never follow the pointer.
struct Binding {
    std::uint32_t getter, slot;
};
inline constexpr Binding june{0x988B20, 0x34C40A0};
inline constexpr Binding november{0x988FA0, 0x34D8DB0};

inline bool active(const std::uint8_t *image, Binding b = game_layout::updated ? november : june) {
    if (!image) return false;
    // Validate the entire mov rax, [rip + disp32] / ret before reading game data.
    const auto *p = image + b.getter;
    std::uint32_t disp;
    std::memcpy(&disp, p + 3, sizeof disp);
    if (p[0] != 0x48 || p[1] != 0x8B || p[2] != 0x05 || p[7] != 0xC3 ||
        disp != b.slot - (b.getter + 7)) return false;
    return *reinterpret_cast<const volatile std::uintptr_t *>(image + b.slot) != 0;
}
}
