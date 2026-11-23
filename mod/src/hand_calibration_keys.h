#pragma once

namespace hand_calibration_keys {
struct Edit { int axis=-1; float step=0; explicit operator bool() const { return axis>=0; } };
// Axes match handTrim: pitch/yaw/roll, then back/up/thumb-side position.
// Plain F1-F3 = position, F4-F6 = rotation. Shift reverses; Ctrl+F1-F3
// remains a position alias. Alt combinations belong to explicit diagnostics.
inline Edit edit(int functionKey, bool control, bool alt, bool shift) {
    if (alt || functionKey<1 || functionKey>6 || (control && functionKey>3)) return {};
    const bool position=functionKey<=3;
    return {position?functionKey+2:functionKey-4,(shift?-1.f:1.f)*(position?1.f:5.f)};
}
}
