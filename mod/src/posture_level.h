// GoTVR 0.22.228: the view keeps its height on Jin's body when your posture settles (owner 2026-11-13: "it feels like my headset height
// relative to jin's body keeps getting lower (usually after bowing) and I had to reset my view frequently").
// His headset log: after a few bows his neck sat 3 to 5 cm lower than at the recentre for over a minute (a relaxed stance), so the view
// sat 3 to 5 cm low in Jin's body until he recentred. The view's height is the tracked head against the height it had at the recentre;
// nothing ever brought a settled posture back to Jin's eye level.
// Now a SMALL height difference (inside bandCm) that is held with a level head and a still neck is taken out of the recentre reference at
// rateCmPerSecond; standing taller than the reference raises it quickly. A bow (head pitched), a crouch or sitting down (outside the band)
// and anything moving are left exactly as they are. Measured at the neck pivot, like spine_follow.h, so looking down is not a height.
// Pure math - tested in tools/posture_level_test.cpp. OpenXR head pose: metres, y up, -z forward; quaternion x y z w.
#pragma once
#include <cmath>
namespace posture_level {
struct Config {
    float neckDownCm = 13.0f, neckBackCm = 8.0f;
    float bandCm = 12.0f;             // only a difference this small is posture; more is a crouch / a seat and stays
    float rateCmPerSecond = 2.0f;     // how fast a lower settled posture is taken out
    float upSeconds = 0.4f;           // a taller one is followed this fast
    float holdSeconds = 0.8f;         // held this long, still and level, before it counts
    float levelDeg = 25.0f;           // the head's pitch (up or down) within this
    float stillCmPerSecond = 6.0f;    // the neck slower than this
};
struct State { bool have = false; float last[3] = {0, 0, 0}; float steady = 0.0f; float offsetCm = 0.0f; };
inline void reset(State &s) { s = State{}; }
// refY: the reference's height (the head's y at the recentre, metres). Returns the change for it in METRES (0 = none).
inline float step(State &s, const float p[3], const float q[4], float refY, bool allowed, float dt, const Config &c = Config()) {
    float n2 = 0.0f; for (int i = 0; i < 4; i++) { if (!std::isfinite(q[i])) return 0.0f; n2 += q[i] * q[i]; }
    for (int i = 0; i < 3; i++) if (!std::isfinite(p[i])) return 0.0f;
    if (!(n2 > 0.5f && n2 < 2.0f) || !std::isfinite(refY) || !std::isfinite(dt) || dt <= 0.0f) return 0.0f;
    if (dt > 0.2f) dt = 0.2f;
    const float k = 1.0f / std::sqrt(n2), x = q[0] * k, y = q[1] * k, z = q[2] * k, w = q[3] * k;
    auto rot = [&](const float v[3], float o[3]) { const float tx = 2.0f * (y * v[2] - z * v[1]), ty = 2.0f * (z * v[0] - x * v[2]), tz = 2.0f * (x * v[1] - y * v[0]);
        o[0] = v[0] + w * tx + (y * tz - z * ty); o[1] = v[1] + w * ty + (z * tx - x * tz); o[2] = v[2] + w * tz + (x * ty - y * tx); };
    const float off[3] = {0.0f, -c.neckDownCm, c.neckBackCm}, f0[3] = {0.0f, 0.0f, -1.0f}; float o[3], f[3]; rot(off, o); rot(f0, f);
    const float neck[3] = {p[0] * 100.0f + o[0], p[1] * 100.0f + o[1], p[2] * 100.0f + o[2]};
    const float pitch = std::asin(f[1] < -1.0f ? -1.0f : f[1] > 1.0f ? 1.0f : f[1]) * 57.2957795f;
    float speed = 1e9f;
    if (s.have) { const float d[3] = {neck[0] - s.last[0], neck[1] - s.last[1], neck[2] - s.last[2]}; speed = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / dt; }
    s.have = true; s.last[0] = neck[0]; s.last[1] = neck[1]; s.last[2] = neck[2];
    const float offset = neck[1] - (refY * 100.0f - c.neckDownCm);   // + = taller than at the recentre
    s.offsetCm = offset;
    const bool steady = allowed && std::fabs(pitch) < c.levelDeg && speed < c.stillCmPerSecond && std::fabs(offset) <= c.bandCm;
    s.steady = steady ? s.steady + dt : 0.0f;
    if (!steady || s.steady < c.holdSeconds || std::fabs(offset) < 0.05f) return 0.0f;   // half a millimetre is level
    float d;
    if (offset > 0.0f) d = offset * (c.upSeconds > 0.0f ? -std::expm1(-dt / c.upSeconds) : 1.0f);
    else { const float m = c.rateCmPerSecond * dt; d = -offset < m ? offset : -m; }
    return d * 0.01f;
}
} // namespace posture_level
