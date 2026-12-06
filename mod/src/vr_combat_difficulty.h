#pragma once

#include <cwchar>

namespace vr_difficulty {

enum class Mode { Default, Easy, Hard };

inline Mode parse(const wchar_t* value) {
    if (value && std::wcscmp(value, L"easy") == 0) return Mode::Easy;
    if (value && std::wcscmp(value, L"hard") == 0) return Mode::Hard;
    return Mode::Default;
}

// Always derive the effective settings from the fully loaded profile.
inline float window(Mode mode, float base) {
    if (mode == Mode::Easy) return base * 1.25f;
    if (mode == Mode::Hard) return base * 0.80f;
    return base;
}

inline int window(Mode mode, int base) {
    if (mode == Mode::Default || base <= 0) return base;
    return static_cast<int>(window(mode, static_cast<float>(base)) + 0.5f);
}

inline float crossing(Mode mode, float base) {
    if (mode == Mode::Easy) return base < 5.0f ? 0.0f : base - 5.0f;
    if (mode == Mode::Hard) return base > 85.0f ? 90.0f : base + 5.0f;
    return base;
}

} // namespace vr_difficulty
