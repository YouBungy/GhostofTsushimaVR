#pragma once
#include <cmath>
namespace movement_policy {
constexpr float degrees = 57.295779513f;
inline float wrap(float x) { return std::remainder(x, 360.0f); }
// Ground locomotion uses projected forward, never forward + head-up: adding
// the up vector lets head roll steer the stick and the body sideways.
struct Heading {
    float yaw = 0, turn = 0;
    bool valid = false, held = false;
    void reset() { valid = false; held = false; }
    bool update(float x, float y, float z, float userTurn, float fallbackYaw) {
        if (!std::isfinite(x+y+z+userTurn+fallbackYaw)) return false;
        const float horizontal = std::sqrt(x*x+y*y), length = std::sqrt(x*x+y*y+z*z);
        if (length < 1e-5f) return false;
        const float h = horizontal / length;
        if (!valid) { yaw = h > .17364818f ? std::atan2(y,x)*degrees : fallbackYaw; turn = userTurn; valid = true; }
        // Only hold near the vertical singularity (80 deg); release at 75 deg.
        // Looking down at a weapon at 45-70 degrees must still allow normal yaw.
        if (h < .17364818f) held = true; else if (h > .25881905f) held = false;
        if (held) yaw = wrap(yaw + wrap(userTurn-turn));
        else yaw = std::atan2(y,x)*degrees;
        turn = userTurn; return true;
    }
};
inline void rotate(float &x, float &y, float relativeYaw) {
    const float a = relativeYaw / degrees, c = std::cos(a), s = std::sin(a), ox = x;
    x = ox*c-y*s; y = ox*s+y*c;
}
inline float intendedYaw(float basis, float x, float y) {
    return wrap(basis + std::atan2(-x,y)*degrees);
}
}
