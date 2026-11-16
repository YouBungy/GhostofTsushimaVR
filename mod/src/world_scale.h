#pragma once

#include <cmath>
#include <cstdint>
#include <cwchar>
#include <cwctype>
#include <limits>

namespace world_scale {
constexpr float defaultUnitsPerMetre = 100.f;

// Preserve the legacy integer syntax, including numeric prefixes and the
// integer part of a decimal value. Reject zero, negative and overflowing values
// before either the native or tracking unit scale can be used as a divisor.
inline float legacyUnitsPerMetre(const wchar_t *text) {
    if (!text) return defaultUnitsPerMetre;
    while (std::iswspace(*text)) ++text;
    if (*text == L'-') return defaultUnitsPerMetre;
    if (*text == L'+') ++text;
    int base = 10;
    if (text[0] == L'0') {
        if (text[1] == L'x') base = 16;
        else if (text[1] == L'o') base = 8;
        else if (text[1] == L'b') base = 2;
        if (base != 10) text += 2;
    }
    if (*text == L'+' || *text == L'-' || std::iswspace(*text)) return defaultUnitsPerMetre;
    wchar_t *end = nullptr;
    const long long units = std::wcstoll(text, &end, base);
    return end != text && units > 0 && units <= std::numeric_limits<int32_t>::max()
        ? static_cast<float>(units) : defaultUnitsPerMetre;
}

inline float finiteProfileNumber(const wchar_t *text, float fallback) {
    if (!text) return fallback;
    wchar_t *end = nullptr;
    const float value = std::wcstof(text, &end);
    return end != text && !*end && std::isfinite(value) ? value : fallback;
}
// The legacy calibrated units-per-metre is the baseline. At scale 2 an
// authored metre takes twice the real movement to cross, hence half the units
// per tracking metre. The pending default of 1 leaves calibration intact.
constexpr float trackingUnitsPerMetre(float legacy, float multiplier) {
    return multiplier >= 0.5f && multiplier <= 2.0f ? legacy / multiplier : legacy;
}
}
