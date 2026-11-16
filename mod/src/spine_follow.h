// GoTVR 0.22.227: the drawn torso follows a bow or a lean (owner 2026-11-13: "I want to be able to bow and such and have the chest follow
// with spine rotation centered at the hips, right now it is very static").
// Before: the drawn body was kept under the headset as one upright piece - lean forward and the whole standing body slid forward with you.
// Now: the tracked head is read as the top of a spine whose lower end (the hips) stays where it was while you stood upright. The joints
// above the pelvis are turned about the hip centre (half of the angle at the lowest spine joint, the rest spread up to the chest), then
// the whole pose is moved so the neck is back under the headset - the hips end up behind you, as your own do.
// What counts as a bend (VR Modding Playbook ch. 12: "HMD pitch is at most evidence. Height loss plus downward HMD pitch can suggest crouch
// or chest bend, but direct pitch coupling makes the torso fold whenever the player looks down"):
//   - everything is measured at the NECK PIVOT (13 cm under / 8 cm behind the eyes, turned with the head), so nodding or looking at your
//     feet moves this point only 1-3 cm (a real neck is not one pivot);
//   - the bend is never more than the neck's height loss allows (a rigid spine of length L bent by t lowers the neck by L (1 - cos t));
//   - and it needs a sign of a bend: the neck TRAVELLED from where it was upright (more than 5 cm; the bend goes that way - a lean, a
//     dodge, a bow with the head level), or the head PITCHES down (a bow looking where you bow; forward). The pitch alone needs 2.5 cm of
//     height loss before it counts at all and 7.5 cm for the full angle, so looking down at your own body does not fold it. A crouch
//     straight down with a level head bends nothing; a neck that stays low with no sign of a bend becomes the new standing height.
// Measured with a simulated person (tools/spine_follow_test.cpp, hips going back 0.4 cm per degree): a real bow of 15 / 20 / 25 / 30 / 40
// degrees is drawn as 1 / 10 / 17 / 29 / 39 degrees looking where you bow, 0 / 9 / 17 / 24 / 36 with the head level. Small bows show
// less than they are - the price of a body that keeps still when you look down at it.
// One tracked point cannot tell more: the hips are assumed to stay, and the spine is aimed at the head.
// Pure math - tested in tools/spine_follow_test.cpp. Pose: model space, x forward, y left, z up; 16 floats per joint (rows 0..2 the axes,
// row 3 the position); parents precede children.
#pragma once
#include <cmath>
#include <cstdint>
namespace spine_follow {
constexpr float kRad = 0.01745329252f;
struct Config {
    float neckDownCm = 13.0f, neckBackCm = 8.0f;         // the neck pivot from the eyes, in the head's own axes
    float minDropCm = 2.5f;                              // pitch-led: up to here a lower neck bends nothing (looking down at yourself); all of it counts from 3 x
    float travelMinDropCm = 0.8f;                        // travel-led: the same, for a neck that also went somewhere
    float travelDeadCm = 5.0f, travelGain = 3.0f;        // sideways / forward travel of the neck -> angle (x 3: a bowing person's hips go back and the first cm are lost; the height loss is the real limit)
    float pitchStartDeg = 10.0f, pitchFullDeg = 30.0f;   // the head's downward pitch counts as evidence over this range
    float maxFwdDeg = 60.0f, maxBackDeg = 10.0f, maxSideDeg = 35.0f;
    float backPitchStartDeg = 8.0f, backPitchEndDeg = 20.0f;   // a backward lean counts with a level head only: looking UP moves a real neck back and down by itself (owner 2026-11-13: "when looking up fast, it felt like the body might have been bending backwards"; his log: 4.7 deg back, 7.1 at most)
    float riseSeconds = 0.5f;                            // the standing height follows a taller neck this fast ...
    float settleCmPerSecond = 4.0f;                      // ... and a lower one this slowly, only while nothing is bent (sitting down is learned)
    float anchorSmallSeconds = 4.0f;                     // see the upright place below
    float anchorSeconds = 0.4f, anchorBentSeconds = 20.0f; // the upright place follows you while upright (neck within travelMinDropCm of standing); bent, only very slowly (a lean you hold stays; 4 s lost half of it in 2 s in the game)
    float smoothSeconds = 0.10f;
};
struct State {
    bool have = false; float standCm = 0.0f, ax = 0.0f, az = 0.0f, yaw = 0.0f;
    float bend[2] = {0.0f, 0.0f};                        // radians, in the body's frame: [0] forward, [1] to the left
    float dropCm = 0.0f, travelCm = 0.0f, pitchDeg = 0.0f;   // for the log
};
struct Head { float p[3]; float q[4]; };                 // OpenXR: metres, y up, -z forward; quaternion x y z w
inline float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
inline float blend(float dt, float seconds) { return seconds > 0.0f ? -std::expm1(-dt / seconds) : 1.0f; }
inline void rotate(const float q[4], const float v[3], float o[3]) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float tx = 2.0f * (y * v[2] - z * v[1]), ty = 2.0f * (z * v[0] - x * v[2]), tz = 2.0f * (x * v[1] - y * v[0]);
    o[0] = v[0] + w * tx + (y * tz - z * ty); o[1] = v[1] + w * ty + (z * tx - x * tz); o[2] = v[2] + w * tz + (x * ty - y * tx);
}
inline void reset(State &s) { s = State{}; }
// One tracking sample. headRelYaw: the head's heading minus the drawn body's heading (radians, + = to the left); spineCm: hip centre ->
// neck in the pose; allowed: the body is the player's (not riding, not an animation the game owns). Returns the bend's size in radians.
inline float step(State &s, const Head &h, float headRelYaw, float spineCm, bool allowed, float dt, const Config &c = Config()) {
    float n2 = 0.0f; for (int i = 0; i < 4; i++) { if (!std::isfinite(h.q[i])) return 0.0f; n2 += h.q[i] * h.q[i]; }
    for (int i = 0; i < 3; i++) if (!std::isfinite(h.p[i])) return 0.0f;
    if (!(n2 > 0.5f && n2 < 2.0f) || !std::isfinite(dt) || dt < 0.0f || !std::isfinite(headRelYaw)) return 0.0f;
    dt = dt > 0.2f ? 0.2f : dt;
    const float qn = 1.0f / std::sqrt(n2), q[4] = {h.q[0] * qn, h.q[1] * qn, h.q[2] * qn, h.q[3] * qn};
    const float off[3] = {0.0f, -c.neckDownCm, c.neckBackCm}, fwdL[3] = {0.0f, 0.0f, -1.0f}; float o[3], f[3]; rotate(q, off, o); rotate(q, fwdL, f);
    const float nx = h.p[0] * 100.0f + o[0], ny = h.p[1] * 100.0f + o[1], nz = h.p[2] * 100.0f + o[2];
    const float pitchDown = -std::asin(clampf(f[1], -1.0f, 1.0f)) / kRad; const float fl = std::sqrt(f[0] * f[0] + f[2] * f[2]);
    if (fl > 0.17f) s.yaw = std::atan2(-f[0], -f[2]);   // steeper than 80 degrees: the last heading is kept (no heading there)
    if (!s.have) { s.have = true; s.standCm = ny; s.ax = nx; s.az = nz; }
    if (ny > s.standCm) s.standCm += (ny - s.standCm) * blend(dt, c.riseSeconds);
    const float drop = s.standCm - ny;
    auto gate = [](float x, float lo, float hi) { const float g = clampf((x - lo) / (hi - lo > 1e-3f ? hi - lo : 1e-3f), 0.0f, 1.0f); return g * g * (3.0f - 2.0f * g); };
    // where the neck is from its upright place, in the head's own level axes: forward and left
    const float dx = nx - s.ax, dz = nz - s.az, sy = std::sin(s.yaw), cy = std::cos(s.yaw);
    const float tf = dx * -sy + dz * -cy, tl = dx * -cy + dz * sy, travel = std::sqrt(tf * tf + tl * tl);
    const bool spineOk = std::isfinite(spineCm) && spineCm > 20.0f;
    const float byDrop = spineOk ? std::acos(clampf(1.0f - drop / spineCm, 0.0f, 1.0f)) : 0.0f;   // what the height loss allows
    // A, led by the neck's TRAVEL (a lean, a bow with the head level): toward where the neck went. Looking down slides this point 2-3 cm, so the first
    //    travelDeadCm count for nothing; the height loss gates it from travelMinDropCm (a step sideways standing tall is not a lean).
    float A[2] = {0.0f, 0.0f}, evA = 0.0f;
    if (spineOk && travel > c.travelDeadCm) { evA = c.travelGain * std::asin(clampf((travel - c.travelDeadCm) / spineCm, 0.0f, 1.0f));
        const float a = std::fmin(evA, byDrop * gate(drop, c.travelMinDropCm, 3.0f * c.travelMinDropCm)); A[0] = a * tf / travel; A[1] = a * tl / travel; }
    // B, led by the head's downward PITCH (a bow looking where you bow): forward. A real neck is not one pivot - looking down at yourself lowers this
    //    point by 1-3 cm - so the height loss counts from minDropCm only, fully from 3 x. (The owner looks down at the body a lot; it must keep still.)
    const float evB = clampf(pitchDown, 0.0f, 90.0f) * kRad * gate(pitchDown, c.pitchStartDeg, c.pitchFullDeg);
    const float B = std::fmin(evB, byDrop * gate(drop, c.minDropCm, 3.0f * c.minDropCm));
    float L[2] = {A[0], A[1]};   // in the head's frame
    if (B > std::sqrt(A[0] * A[0] + A[1] * A[1])) {   // the pitch says more than the travel: its size - toward where the neck went when that is known, else forward
        float dx = 1.0f, dy = 0.0f;                   // (in the game a lean to the left turned into a forward bow the moment the head looked down)
        if (travel > 1e-3f) { const float wt = gate(travel, c.travelDeadCm, 2.0f * c.travelDeadCm); dx = wt * tf / travel + (1.0f - wt); dy = wt * tl / travel; const float n = std::sqrt(dx * dx + dy * dy); if (n > 1e-3f) { dx /= n; dy /= n; } else { dx = 1.0f; dy = 0.0f; } }
        L[0] = B * dx; L[1] = B * dy; }
    const float m = evA > evB ? evA : evB;                                                             // any sign of a bend at all
    float tgt[2] = {0.0f, 0.0f};
    if (allowed && spineOk && drop > 0.0f) {
        const float cr = std::cos(headRelYaw), sr = std::sin(headRelYaw);   // into the body's frame
        tgt[0] = clampf(cr * L[0] - sr * L[1], -c.maxBackDeg * kRad, c.maxFwdDeg * kRad); tgt[1] = clampf(sr * L[0] + cr * L[1], -c.maxSideDeg * kRad, c.maxSideDeg * kRad);
        if (tgt[0] < 0.0f) tgt[0] *= 1.0f - gate(-pitchDown, c.backPitchStartDeg, c.backPitchEndDeg);   // not while looking up
    }
    const bool bent = tgt[0] != 0.0f || tgt[1] != 0.0f;
    // a lower neck with NO sign of a bend (level head, straight down: sitting down, a crouch) slowly becomes the standing height - and so does one
    // that is MOSTLY down: the height loss would allow over 1.5 x the angle the signs suggest (sitting down moves the head 10-20 cm too; with the
    // upright place kept for 20 s that would draw a seated player bent for half a minute). There the upright place follows in 2 s as well.
    const bool mostlyDown = drop > 3.0f * c.minDropCm && byDrop > 1.5f * m;
    if ((m <= 1e-6f || mostlyDown) && ny < s.standCm) { const float d = c.settleCmPerSecond * dt; s.standCm = s.standCm - ny > d ? s.standCm - d : ny; }
    // bent: slowly - the less the neck came down, the less sure it is a lean and not a step you took (one point cannot tell them apart; only time
    // can): anchorSmallSeconds at minDropCm, anchorBentSeconds from 3 x minDropCm. A clear lean or bow holds; a doubtful small one fades in seconds.
    { const float bentS = c.anchorSmallSeconds + (c.anchorBentSeconds - c.anchorSmallSeconds) * gate(drop, c.minDropCm, 3.0f * c.minDropCm);
      const float k = blend(dt, drop <= c.travelMinDropCm ? c.anchorSeconds : mostlyDown ? 2.0f : bentS); s.ax += (nx - s.ax) * k; s.az += (nz - s.az) * k; }
    const float k = blend(dt, c.smoothSeconds); for (int i = 0; i < 2; i++) { s.bend[i] += (tgt[i] - s.bend[i]) * k; if (!bent && std::fabs(s.bend[i]) < 1e-4f) s.bend[i] = 0.0f; }
    s.dropCm = drop > 0.0f ? drop : 0.0f; s.travelCm = travel; s.pitchDeg = pitchDown;
    return std::sqrt(s.bend[0] * s.bend[0] + s.bend[1] * s.bend[1]);
}
struct Chain { int n = 0; int joint[8] = {-1, -1, -1, -1, -1, -1, -1, -1}; };   // the spine joints, lowest first, the chest last
// The joints from just above the pelvis up to the chest. chest = the lowest joint above both arms; hipL / hipR = the thigh joints.
// A joint that is an ancestor of a thigh is the pelvis (or the root) and is never part of the chain - the legs must not turn.
inline bool findChain(const int16_t *par, int cnt, int chest, int hipL, int hipR, Chain &out) {
    out = Chain{}; if (!par || cnt <= 0 || chest < 0 || chest >= cnt || hipL < 0 || hipL >= cnt || hipR < 0 || hipR >= cnt) return false;
    auto isAnc = [&](int a, int j) { for (int q = j, g = 0; q >= 0 && q < cnt && g < 512; q = par[q], g++) if (q == a) return true; return false; };
    int up[8], n = 0;
    for (int j = chest, g = 0; j >= 0 && j < cnt && g < 512; j = par[j], g++) {
        if (isAnc(j, hipL) || isAnc(j, hipR)) break;
        if (n == 8) { for (int i = 1; i < 8; i++) up[i - 1] = up[i]; n = 7; }
        up[n++] = j; }
    if (n == 0) return false;
    for (int i = 0; i < n; i++) out.joint[i] = up[n - 1 - i];
    out.n = n; return true;
}
inline bool below(const int16_t *par, int cnt, int root, int j) { for (int q = j, g = 0; q >= 0 && q < cnt && g < 512; q = par[q], g++) if (q == root) return true; return false; }
// Bends the pose by angle (radians) toward the heading bowYaw (radians about +z, model space), about pivot (the hip centre) for the lowest
// chain joint and about each further chain joint's own place for its share; then moves EVERY joint so that joint `keep` (the neck) is
// horizontally where it was. scratch: cnt bytes. Returns false (pose untouched) on bad input.
inline bool apply(float *pose, const int16_t *par, int cnt, const Chain &c, const float pivot[3], float angle, float bowYaw, int keep, uint8_t *scratch) {
    if (!pose || !par || !scratch || !pivot || cnt <= 0 || c.n <= 0 || c.n > 8 || keep < 0 || keep >= cnt || !std::isfinite(angle) || !std::isfinite(bowYaw) || std::fabs(angle) < 1e-5f) return false;
    for (int i = 0; i < c.n; i++) if (c.joint[i] < 0 || c.joint[i] >= cnt) return false;
    for (int i = 0; i < 3; i++) if (!std::isfinite(pivot[i])) return false;
    const float k[3] = {-std::sin(bowYaw), std::cos(bowYaw), 0.0f};   // up x heading: a positive turn tips "up" toward the heading
    const float keep0[2] = {pose[(size_t)keep * 16 + 12], pose[(size_t)keep * 16 + 13]};
    for (int i = 0; i < c.n; i++) {
        const float share = c.n == 1 ? 1.0f : i == 0 ? 0.5f : 0.5f / (float)(c.n - 1), a = angle * share, cs = std::cos(a), sn = std::sin(a), t = 1.0f - cs;
        const float R[9] = {cs + k[0] * k[0] * t, k[0] * k[1] * t - k[2] * sn, k[0] * k[2] * t + k[1] * sn,
                            k[1] * k[0] * t + k[2] * sn, cs + k[1] * k[1] * t, k[1] * k[2] * t - k[0] * sn,
                            k[2] * k[0] * t - k[1] * sn, k[2] * k[1] * t + k[0] * sn, cs + k[2] * k[2] * t};
        const int root = c.joint[i]; float pv[3];
        if (i == 0) { pv[0] = pivot[0]; pv[1] = pivot[1]; pv[2] = pivot[2]; }
        else { const float *m = pose + (size_t)root * 16 + 12; pv[0] = m[0]; pv[1] = m[1]; pv[2] = m[2]; }
        for (int j = 0; j < cnt; j++) { const int p = par[j]; scratch[j] = (j == root || (p >= 0 && p < j && scratch[p])) ? 1 : 0; }   // parents precede children
        for (int j = 0; j < cnt; j++) {
            if (!scratch[j]) continue;
            float *m = pose + (size_t)j * 16;
            for (int r = 0; r < 3; r++) { const float x = m[4 * r], y = m[4 * r + 1], z = m[4 * r + 2]; m[4 * r] = R[0] * x + R[1] * y + R[2] * z; m[4 * r + 1] = R[3] * x + R[4] * y + R[5] * z; m[4 * r + 2] = R[6] * x + R[7] * y + R[8] * z; }
            const float x = m[12] - pv[0], y = m[13] - pv[1], z = m[14] - pv[2];
            m[12] = pv[0] + R[0] * x + R[1] * y + R[2] * z; m[13] = pv[1] + R[3] * x + R[4] * y + R[5] * z; m[14] = pv[2] + R[6] * x + R[7] * y + R[8] * z; }
    }
    const float dx = keep0[0] - pose[(size_t)keep * 16 + 12], dy = keep0[1] - pose[(size_t)keep * 16 + 13];
    for (int j = 0; j < cnt; j++) { pose[(size_t)j * 16 + 12] += dx; pose[(size_t)j * 16 + 13] += dy; }
    return true;
}
} // namespace spine_follow
