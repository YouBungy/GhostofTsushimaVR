#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
// 0.22.238 (owner, 15 Nov after build 237: "we need to stop Jin's animation when sprinting with the horse, because his body clips through the camera and
// leans too far down"). At a gallop Jin rises in the stirrups and leans far forward over the horse's neck; the first-person view rides his animated head, so
// it went forward and down with it, and the drawn chest came up through it.
// In the saddle the upper body is now kept upright: every joint above the pelvis is turned, as one rigid piece about the hip centre, by the rotation that
// takes the direction hips -> neck back onto its direction when Jin SITS (ref: learned while he sits - the thigh near level - and is within 25 deg of
// straight up; straight up until then). The same rotation says where the neck would be without the lean; the difference (fix) is published so the view is
// taken from the upright head instead of the leaning one. The seat itself - the hips going up and down with the horse - is left as it is.
// It fades in 1.2 s after riding begins (the mount animation is not straightened) over 0.4 s, and out at once when riding ends.
// Poses are row-major 4x4 per joint: rows 0..2 the axes, floats 12..14 the place (model space, z up).
namespace ride_upright {
constexpr float sideMax = 0.14f;   // the most a seated rider's hips -> neck line leans to a side (its sideways part; 8 deg)
inline bool seatBelievable(const float *line) { return line && std::isfinite(line[0] + line[1] + line[2]) && line[2] > 0.8f && line[2] <= 1.0001f && std::fabs(line[1]) <= sideMax; }
inline bool norm(float *v) { const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (!(l > 1e-6f) || !std::isfinite(l)) return false; v[0] /= l; v[1] /= l; v[2] /= l; return true; }
// R (row-major 3x3, acting on column vectors: v' = R v): the shortest turn that takes unit a onto unit b, scaled by w (0..1) in angle; false when there is nothing to turn
inline bool between(const float *a, const float *b, float w, float maxDeg, float R[9], float *angDeg) {
    float ax[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; const float sn = std::sqrt(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]), cs = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    float ang = std::atan2(sn, cs); if (angDeg) *angDeg = ang * 57.2957795f;
    if (!(ang > 0.0087f) || !std::isfinite(ang) || !norm(ax) || ang * 57.2957795f > maxDeg) return false;   // under half a degree, or more than a lean can be
    ang *= w < 0.0f ? 0.0f : w > 1.0f ? 1.0f : w; const float c = std::cos(ang), s = std::sin(ang), t = 1.0f - c, x = ax[0], y = ax[1], z = ax[2];
    R[0] = t * x * x + c; R[1] = t * x * y - s * z; R[2] = t * x * z + s * y; R[3] = t * x * y + s * z; R[4] = t * y * y + c; R[5] = t * y * z - s * x; R[6] = t * x * z - s * y; R[7] = t * y * z + s * x; R[8] = t * z * z + c;
    return ang > 1e-5f; }
inline void mul(const float R[9], const float *v, float *o) { const float x = v[0], y = v[1], z = v[2]; o[0] = R[0] * x + R[1] * y + R[2] * z; o[1] = R[3] * x + R[4] * y + R[5] * z; o[2] = R[6] * x + R[7] * y + R[8] * z; }
// turn joint `top` and everything under it about pivot. parents[j] < j is not assumed: membership is found by walking up (scratch: one byte per joint).
inline int rotate(float *pose, const int16_t *parents, int cnt, int top, const float pivot[3], const float R[9], uint8_t *scratch) {
    if (!pose || !parents || top < 0 || top >= cnt) return 0; std::memset(scratch, 0, (size_t)cnt); scratch[top] = 1; int n = 0;
    for (int j = 0; j < cnt; j++) { if (scratch[j] == 0) { int k = j, g = 0; uint8_t in = 2; while (k >= 0 && k < cnt && g++ < 256) { if (scratch[k] == 1) { in = 1; break; } if (scratch[k] == 2 && k != j) break; k = parents[k]; } scratch[j] = in; }
        if (scratch[j] != 1) continue; float *M = pose + (size_t)j * 16;
        for (int r = 0; r < 3; r++) { float o[3]; mul(R, M + 4 * r, o); M[4 * r] = o[0]; M[4 * r + 1] = o[1]; M[4 * r + 2] = o[2]; }
        const float d[3] = {M[12] - pivot[0], M[13] - pivot[1], M[14] - pivot[2]}; float o[3]; mul(R, d, o); M[12] = pivot[0] + o[0]; M[13] = pivot[1] + o[1]; M[14] = pivot[2] + o[2]; n++; }
    return n; }
// 0.22.239 (owner, after build 238: "jin's chest still moved forward when sprinting with the horse which is bad"): the turn alone left the hips where the
// gallop puts them - Jin stands in the stirrups, hips up and forward of the saddle - and the chest went forward with them. The hip centre's place while he
// SITS is learned too (refPv, with ref), and seat() gives the move that puts the hips back there; the caller moves the whole body by it and the view with it.
struct State {
    float ref[3] = {0.0f, 0.0f, 1.0f}, t = 0.0f, w = 0.0f, lastDeg = 0.0f; bool refLearned = false; uint32_t applied = 0;
    float refPv[3] = {0.0f, 0.0f, 0.0f}, lastShift[3] = {0.0f, 0.0f, 0.0f}; bool pvLearned = false, sitting = false;
    void off() { t = 0.0f; w = 0.0f; lastDeg = 0.0f; sitting = false; lastShift[0] = lastShift[1] = lastShift[2] = 0.0f; }
    // call after step(), same tick. pv: the hip centre now (model space). tr: the move for the whole body (already faded with w). maxLen: the longest move
    // believed (model units) - beyond it nothing is moved (not a rider's rise: a fall, a dismount). Returns true when there is something to move.
    bool seat(const float *pv, float dt, float tr[3], float maxLen) {
        tr[0] = tr[1] = tr[2] = 0.0f; if (!pv || !std::isfinite(pv[0] + pv[1] + pv[2])) return false; if (!(dt > 0.0f) || !std::isfinite(dt)) dt = 0.0f; if (dt > 0.05f) dt = 0.05f;
        if (sitting) { const float a = pvLearned ? 1.0f - std::exp(-dt / 0.5f) : 1.0f; for (int k = 0; k < 3; k++) refPv[k] += (pv[k] - refPv[k]) * a; pvLearned = true; }
        if (!pvLearned || w <= 0.0f) { lastShift[0] = lastShift[1] = lastShift[2] = 0.0f; return false; }
        const float d[3] = {refPv[0] - pv[0], refPv[1] - pv[1], refPv[2] - pv[2]}; const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        for (int k = 0; k < 3; k++) lastShift[k] = d[k];
        if (!(len > 1e-4f) || len > maxLen) return false;
        for (int k = 0; k < 3; k++) tr[k] = d[k] * w; return true; }
    // d: hips -> neck (model space). seated: Jin sits (the thigh near level). Returns true with R to apply and fix = where the neck goes minus where it is.
    bool step(const float *d, bool seated, float dt, float R[9], float fix[3], float startS = 1.2f, float fadeS = 0.4f, float maxDeg = 75.0f) {
        fix[0] = fix[1] = fix[2] = 0.0f; if (!(dt > 0.0f) || !std::isfinite(dt)) dt = 0.0f; if (dt > 0.05f) dt = 0.05f; t += dt;
        float n[3] = {d[0], d[1], d[2]}; if (!norm(n)) return false;
        { float k = (t - startS) / (fadeS > 0.01f ? fadeS : 0.01f); k = k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k; w = k * k * (3.0f - 2.0f * k); }
        // 22 Nov (owner: "going on the horse to the castle, my head wasn't over my body"; his ini's saved seat was a line 16 deg to the LEFT and 11 deg
        // forward of straight up, and the ride was turned 34 deg onto it - the view 58 cm sideways): a rider who SITS does not lean sideways. A line more
        // than 8 deg to either side (0.14) is not a seat and teaches nothing (the forward / back limit stays 25 deg).
        sitting = seated && t > startS + fadeS && n[2] > 0.906f && std::fabs(n[1]) <= sideMax;
        if (sitting) {   // sitting, within 25 deg of straight up: this is "upright"
            const float a = refLearned ? 1.0f - std::exp(-dt / 0.5f) : 1.0f; for (int k = 0; k < 3; k++) ref[k] += (n[k] - ref[k]) * a; if (!norm(ref)) { ref[0] = ref[1] = 0.0f; ref[2] = 1.0f; } refLearned = true; }
        if (w <= 0.0f) { lastDeg = 0.0f; return false; }
        float ang = 0.0f; if (!between(n, ref, w, maxDeg, R, &ang)) { lastDeg = ang <= maxDeg ? 0.0f : ang; return false; }
        lastDeg = ang; float o[3]; mul(R, d, o); for (int k = 0; k < 3; k++) fix[k] = o[k] - d[k]; applied++; return true; }
};
// 29 Nov night (owner: "WHEN RIDING THE HORSE AND I TURN ALL THE WAY AROUND I CAN SEE JIN'S BODY - WE NEED TO PROPERLY PLACE THE HEADSET OVER THE TORSO AND
// ROTATE THE TORSO TO MATCH THE HEADSET DIRECTION ON HORSEBACK"). In the saddle the drawn body kept the horse's direction whatever the head did, so looking
// round put the view over a shoulder, then over the back.
// Everything above the pelvis is now turned to the headset's direction about the upright line through the NECK (so the neck stays where it is - under the
// headset, whose own turn about the player's neck is real - and nothing in the view moves), each spine joint taking a growing share so the waist is not
// wrung at one joint; the pelvis and legs stay on the horse. The turn stops at maxRad either side of the horse's direction and, past it, stays on the side
// it is on (looking right round does not throw the chest through the back to the other side).
// 29 Nov, 22:18 (owner: "Make it so the body always rotates on horse, even beyond the 120 degree threshold"): with maxRad at half a turn or more there is
// no limit - the torso follows the headset all the way round. The turn is then kept CONTINUOUS through the back (cur runs past 180 deg: looking over the
// left shoulder and on round to 200 deg is 200, not -160), so the waist is never thrown from one side's twist to the other's while the chest faces
// backward. Only past three quarters of a turn one way (270 deg) is it taken as the same direction the short way round. A limit under 180 deg is the
// rule as it was.
struct Twist { float cur = 0.0f;
    // headRel: the headset's yaw from the horse's (rad, left positive). Returns the torso's wanted yaw from the horse's.
    float step(float headRel, float dt, float maxRad, float tau = 0.15f) {
        if (!std::isfinite(headRel)) return cur; while (headRel > 3.14159265f) headRel -= 6.2831853f; while (headRel < -3.14159265f) headRel += 6.2831853f;
        if (!(dt > 0.0f) || !std::isfinite(dt)) dt = 0.0f; if (dt > 0.1f) dt = 0.1f;
        if (maxRad >= 3.1415f) { float d = headRel - cur; while (d > 3.14159265f) d -= 6.2831853f; while (d < -3.14159265f) d += 6.2831853f;   // the short way from where the torso is now
            cur += d * (tau > 1e-3f ? 1.0f - std::exp(-dt / tau) : 1.0f); if (!std::isfinite(cur)) cur = 0.0f;
            if (cur > 4.71238898f) cur -= 6.2831853f; else if (cur < -4.71238898f) cur += 6.2831853f; return cur; }
        float t = headRel; if (std::fabs(t) > maxRad) t = ((std::fabs(cur) > 0.35f ? cur : t) >= 0.0f) ? maxRad : -maxRad;
        cur += (t - cur) * (tau > 1e-3f ? 1.0f - std::exp(-dt / tau) : 1.0f); if (!std::isfinite(cur)) cur = 0.0f; return cur; } };
// How far the pose is to be turned to reach `want` (rad, may be past half a turn) when its shoulders face yawNow (-pi..pi, measured in the pose).
// A fresh pose from the game faces about 0, so the turn is about `want` itself - through the back when want is past 180 deg. A pose that already carries
// the turn (copied from the last job) faces `want` the short way round: the difference is small, and it is NOT turned a whole turn again.
inline float twistDelta(float want, float yawNow) {
    if (!std::isfinite(want) || !std::isfinite(yawNow)) return 0.0f;
    float e = want - yawNow; while (e > 3.14159265f) e -= 6.2831853f; while (e < -3.14159265f) e += 6.2831853f;   // the short way
    if (std::fabs(e) < 0.5f) return e;                                           // already there, or nearly: a pose that carries the turn
    float best = e; for (int k = -1; k <= 1; k += 2) { const float c = e + 6.2831853f * (float)k; if (std::fabs(c - want) < std::fabs(best - want)) best = c; }
    return best; }                                                               // the way round that `want` itself goes
// the share of the whole turn spine joint k of n takes itself (lowest first): 1 : 2 : ... : n
// 30 Nov 13:00 (owner: "I LIKED THE ROTATE AROUND HEAD ON HORSE CHANGE, WHY DID YOU GET RID OF IT ... WHEN I GALLOP, THE HEADSET SORT OF JARRINGLY MOVES
// RATHER THAN JUST STAYING LOCKED ON TOP OF THE BODY - FIX IT"). His 12:52 ride (55 s): four times the view was 44 - 74 cm forward of Jin's root while the
// upright neck was 24 - 33 - one step, then a glide back over a second. The view's place sideways / forward was a SUM of three things each smoothed
// over 1 s on its own: the game's leaning head joint (12 - 68 cm forward in a gallop), the upright fix (0 to -59) and the 10:45 move onto the neck
// (-4 to -19). The first of them is taken at once when it jumps 50 cm (a rule for scene changes) - in a gallop it does - and the other two then took
// a second to follow. And whatever the horse did under him (a bank in a turn, a rise) reached the view a second late, so the body slid out from
// under it and back.
// The view is now placed from ONE thing: the upright neck as this job leaves it (after the upright turn, the seat move and the torso's turn - a pose
// copied from the last job carries all three already). It follows it within tau (0.10 s) - locked on the body. The torso turns about that same line,
// so the body turns about the head, and stays centred under it at every heading (his 10:13 order).
struct ViewLock { float p[2] = {0.0f, 0.0f}; bool ok = false; uint64_t at = 0;
    void step(const float *neck, float dt, uint64_t now, float tau) {
        if (!neck || !std::isfinite(neck[0] + neck[1])) return;
        const float k = (!ok || now < at || now - at > 300 || !(dt > 0.0f) || !std::isfinite(dt) || !(tau > 1e-3f)) ? 1.0f : 1.0f - std::exp(-(dt > 0.1f ? 0.1f : dt) / tau);
        p[0] += (neck[0] - p[0]) * k; p[1] += (neck[1] - p[1]) * k; if (!std::isfinite(p[0] + p[1])) { p[0] = neck[0]; p[1] = neck[1]; } ok = true; at = now; } };
// the view's place along one axis: the old one (the game's head, smoothed, + the fix) below, the locked one at w = 1 (w: the upright turn's fade-in,
// so the mount is as it was)
inline float viewMix(float old, float locked, float w) { if (!std::isfinite(locked) || !(w > 0.0f)) return old; if (w > 1.0f) w = 1.0f; return old + (locked - old) * w; }
inline float twistShare(int k, int n) { return (n > 0 && k >= 0 && k < n) ? (float)(k + 1) * 2.0f / (float)(n * (n + 1)) : 0.0f; }
// R: the turn by ang (rad, right-handed) about the unit axis ax
inline void aboutAxis(const float *ax, float ang, float R[9]) { const float c = std::cos(ang), s = std::sin(ang), t = 1.0f - c, x = ax[0], y = ax[1], z = ax[2];
    R[0] = t * x * x + c; R[1] = t * x * y - s * z; R[2] = t * x * z + s * y; R[3] = t * x * y + s * z; R[4] = t * y * y + c; R[5] = t * y * z - s * x; R[6] = t * x * z - s * y; R[7] = t * y * z + s * x; R[8] = t * z * z + c; }
// the yaw (rad, left positive, 0 = the model's forward +x) the line of the two shoulders faces, about the unit axis up. L / R: the left / right shoulder's place.
inline bool shoulderYaw(const float *L, const float *R, const float *up, float *yaw) {
    const float sd[3] = {L[0] - R[0], L[1] - R[1], L[2] - R[2]};   // points left
    float f[3] = {sd[1] * up[2] - sd[2] * up[1], sd[2] * up[0] - sd[0] * up[2], sd[0] * up[1] - sd[1] * up[0]};   // left x up = forward
    float e1[3] = {1.0f - up[0] * up[0], -up[0] * up[1], -up[0] * up[2]}; if (!norm(e1) || !norm(f)) return false;   // the model's forward, levelled
    const float e2[3] = {up[1] * e1[2] - up[2] * e1[1], up[2] * e1[0] - up[0] * e1[2], up[0] * e1[1] - up[1] * e1[0]};   // up x forward = left
    *yaw = std::atan2(f[0] * e2[0] + f[1] * e2[1] + f[2] * e2[2], f[0] * e1[0] + f[1] * e1[1] + f[2] * e1[2]); return std::isfinite(*yaw); }
inline bool selfTest() {
    bool ok = true; const float D = 57.2957795f;
    {   // the turn between two directions; scaled; nothing for the same direction or a turn no lean can be
        const float a[3] = {std::sin(40.0f / D), 0.0f, std::cos(40.0f / D)}, up[3] = {0.0f, 0.0f, 1.0f}; float R[9], o[3], ang = 0;
        ok &= between(a, up, 1.0f, 75.0f, R, &ang) && std::fabs(ang - 40.0f) < 0.01f; mul(R, a, o); ok &= std::fabs(o[0]) < 1e-5f && std::fabs(o[1]) < 1e-5f && std::fabs(o[2] - 1.0f) < 1e-5f;
        ok &= between(a, up, 0.5f, 75.0f, R, nullptr); mul(R, a, o); ok &= std::fabs(std::atan2(o[0], o[2]) * D - 20.0f) < 0.01f;
        ok &= !between(up, up, 1.0f, 75.0f, R, nullptr); const float b[3] = {1.0f, 0.0f, 0.0f}; ok &= !between(b, up, 1.0f, 75.0f, R, &ang) && std::fabs(ang - 90.0f) < 0.01f; }
    {   // a body: pelvis 0, a leg 1 under it, spine 2, chest 3, neck 4, an arm 5 on the chest; leaning 35 deg forward (about y). Upright again: the spine and
        // everything on it turned about the hips, the pelvis and the leg untouched, lengths kept, the neck straight above the hips
        static float P[6 * 16]; std::memset(P, 0, sizeof P); const int16_t par[6] = {-1, 0, 0, 2, 3, 3}; const float L = 35.0f / D, sx = std::sin(L), cz = std::cos(L);
        const float pos[6][3] = {{0, 0, 100}, {0, 10, 60}, {10 * sx, 0, 100 + 10 * cz}, {40 * sx, 0, 100 + 40 * cz}, {60 * sx, 0, 100 + 60 * cz}, {40 * sx, 25, 100 + 40 * cz}};
        for (int j = 0; j < 6; j++) { float *M = P + j * 16; M[0] = M[5] = M[10] = M[15] = 1.0f; if (j >= 2) { M[0] = cz; M[2] = -sx; M[8] = sx; M[10] = cz; } M[12] = pos[j][0]; M[13] = pos[j][1]; M[14] = pos[j][2]; }
        const float pivot[3] = {0, 0, 100}; State s; float R[9], fix[3]; uint8_t sc[6]; bool did = false; const float d[3] = {P[4 * 16 + 12] - pivot[0], P[4 * 16 + 13] - pivot[1], P[4 * 16 + 14] - pivot[2]};
        for (int i = 0; i < 100; i++) ok &= !s.step(d, false, 0.011f, R, fix) && fix[0] == 0.0f;                      // the first 1.1 s: the mount animation is left alone
        for (int i = 0; i < 60; i++) did = s.step(d, false, 0.011f, R, fix);                                          // faded in
        ok &= did && std::fabs(s.w - 1.0f) < 1e-4f && std::fabs(s.lastDeg - 35.0f) < 0.01f && std::fabs(fix[0] + 60.0f * sx) < 1e-3f && std::fabs(fix[2] - 60.0f * (1.0f - cz)) < 1e-3f;
        const int n = rotate(P, par, 6, 2, pivot, R, sc);
        ok &= n == 4 && P[12] == 0.0f && P[14] == 100.0f && P[1 * 16 + 13] == 10.0f && P[1 * 16 + 14] == 60.0f;      // pelvis and leg as they were
        ok &= std::fabs(P[4 * 16 + 12]) < 1e-3f && std::fabs(P[4 * 16 + 14] - 160.0f) < 1e-3f && std::fabs(P[2 * 16 + 14] - 110.0f) < 1e-3f;   // neck and spine straight above the hips
        ok &= std::fabs(P[5 * 16 + 12]) < 1e-3f && std::fabs(P[5 * 16 + 13] - 25.0f) < 1e-3f && std::fabs(P[5 * 16 + 14] - 140.0f) < 1e-3f;      // the arm went with the chest
        ok &= std::fabs(P[3 * 16] - 1.0f) < 1e-4f && std::fabs(P[3 * 16 + 2]) < 1e-4f && std::fabs(P[3 * 16 + 10] - 1.0f) < 1e-4f; }                // its axes upright again
    {   // sitting teaches what upright is (a seat that leans 8 deg is not straightened); a gallop is turned back to THAT; a fall (80 deg off it) is left alone; off: starts over
        State s; float R[9], fix[3]; const float seat[3] = {std::sin(8.0f / D) * 60.0f, 0.0f, std::cos(8.0f / D) * 60.0f}, run[3] = {std::sin(40.0f / D) * 60.0f, 0.0f, std::cos(40.0f / D) * 60.0f}, fall[3] = {std::sin(88.0f / D) * 60.0f, 0.0f, std::cos(88.0f / D) * 60.0f};
        for (int i = 0; i < 300; i++) s.step(seat, true, 0.011f, R, fix); ok &= s.refLearned && std::fabs(std::atan2(s.ref[0], s.ref[2]) * D - 8.0f) < 0.05f && !s.step(seat, true, 0.011f, R, fix);
        ok &= s.step(run, false, 0.011f, R, fix) && std::fabs(s.lastDeg - 32.0f) < 0.1f; float o[3]; mul(R, run, o); ok &= std::fabs(std::atan2(o[0], o[2]) * D - 8.0f) < 0.1f;
        ok &= !s.step(fall, false, 0.011f, R, fix) && fix[0] == 0.0f; s.off(); ok &= s.w == 0.0f && !s.step(run, false, 0.011f, R, fix); }
    {   // the seat: the hips' place is learned while he sits; in the stirrups (hips 14 forward, 9 up) the move puts them back; a fall (hips a metre off) moves nothing
        State s; float R[9], fx[3], tr[3]; const float up[3] = {0.0f, 0.0f, 50.0f}, sit[3] = {2.0f, 0.0f, 90.0f}, rise[3] = {16.0f, 0.0f, 99.0f}, fall[3] = {2.0f, 100.0f, 30.0f};
        for (int i = 0; i < 300; i++) { s.step(up, true, 0.011f, R, fx); s.seat(sit, 0.011f, tr, 60.0f); }
        ok &= s.pvLearned && std::fabs(s.refPv[0] - 2.0f) < 0.01f && std::fabs(s.refPv[2] - 90.0f) < 0.01f && tr[0] == 0.0f && tr[2] == 0.0f;
        s.step(up, false, 0.011f, R, fx); ok &= s.seat(rise, 0.011f, tr, 60.0f) && std::fabs(tr[0] + 14.0f) < 0.05f && std::fabs(tr[2] + 9.0f) < 0.05f && std::fabs(s.refPv[0] - 2.0f) < 0.01f;   // not sitting: the reference stays
        s.step(up, false, 0.011f, R, fx); ok &= !s.seat(fall, 0.011f, tr, 60.0f) && tr[0] == 0.0f && tr[1] == 0.0f;
        State n; n.step(up, false, 0.011f, R, fx); ok &= !n.seat(rise, 0.011f, tr, 60.0f) && !n.pvLearned;   // never seen sitting: nothing is known, nothing moves
        State f; for (int i = 0; i < 300; i++) { f.step(up, true, 0.011f, R, fx); f.seat(sit, 0.011f, tr, 60.0f); } f.off(); f.step(up, false, 0.011f, R, fx); ok &= !f.seat(rise, 0.011f, tr, 60.0f);   // riding begins again: faded in from nothing
        float last = 0.0f; bool grew = true; for (int i = 0; i < 200; i++) { f.step(up, false, 0.011f, R, fx); f.seat(rise, 0.011f, tr, 60.0f); if (-tr[0] < last - 1e-4f) grew = false; last = -tr[0]; } ok &= grew && std::fabs(last - 14.0f) < 0.05f; }
    {   // 22 Nov: a line leaning to the side is not a seat - it teaches nothing, and a saved one like it is not believed (the owner's saved seat)
        State s; float R[9], fx[3]; const float side[3] = {0.1841f * 60.0f, 0.2739f * 60.0f, 0.9440f * 60.0f}, good[3] = {0.14f * 60.0f, 0.05f * 60.0f, 0.989f * 60.0f};
        for (int i = 0; i < 300; i++) s.step(side, true, 0.011f, R, fx); ok &= !s.refLearned && !s.sitting && s.ref[2] == 1.0f;
        for (int i = 0; i < 300; i++) s.step(good, true, 0.011f, R, fx); ok &= s.refLearned && s.sitting;
        const float saved[3] = {0.1841f, 0.2739f, 0.9440f}, fine[3] = {0.20f, 0.02f, 0.9796f}; ok &= !seatBelievable(saved) && seatBelievable(fine); }
    return ok; }
}
