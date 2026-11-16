// GoTVR 0.22.54 / host 0.16.13: the full-view (cinematic) UI as ONE quad both eyes share.
// Until now the host gave each eye its own quad covering that eye's frustum at 1 m. The two frustums are asymmetric
// (each eye's is wider on its outer side), so the same UI image was stretched over a different angular span in each eye:
// anything in it (the "camp liberated" banner, subtitles) sat at a different angle per eye - doubled (owner, u0251:
// "the UI played double on both eyes"). One plane at a fixed distance that covers the union of both eyes' views is
// seen by each eye from its own position, i.e. as a real object at that depth: it fuses, and its edges (the letterbox
// bars) still reach past both eyes' view edges.
// Pure math (no XR types) so the game DLL's self-test can check it.
#pragma once
#include <cmath>
namespace uiq {
static inline void rot(const float q[4], const float v[3], float o[3]) {   // o = q * v (q = x y z w)
    const float tx = 2 * (q[1] * v[2] - q[2] * v[1]), ty = 2 * (q[2] * v[0] - q[0] * v[2]), tz = 2 * (q[0] * v[1] - q[1] * v[0]);
    o[0] = v[0] + q[3] * tx + (q[1] * tz - q[2] * ty); o[1] = v[1] + q[3] * ty + (q[2] * tx - q[0] * tz); o[2] = v[2] + q[3] * tz + (q[0] * ty - q[1] * tx); }
static inline void rotInv(const float q[4], const float v[3], float o[3]) { const float qi[4] = {-q[0], -q[1], -q[2], q[3]}; rot(qi, v, o); }
// q: the view orientation (both eyes share it); p: the two eye positions; fov: each eye's OpenXR angles left, right, up, down
// (radians); D: the plane's distance in front of eye 0 (m); margin: extra size factor (1.04 = 4 %).
// Out: the quad's centre pos (orientation = q) and its size w x h (m). False on a bad input.
static inline bool sharedFull(const float q[4], const float p[2][3], const float fov[2][4], float D, float margin, float pos[3], float &w, float &h) {
    if (!(D > 0.05f)) return false;
    const float dp[3] = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]}; float o1[3]; rotInv(q, dp, o1);   // eye 1 in eye 0's frame
    const float off[2][3] = {{0, 0, 0}, {o1[0], o1[1], o1[2]}};
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    for (int e = 0; e < 2; e++) {
        const float dist = D + off[e][2];   // the plane is at z = -D in eye 0's frame; eye e sits at z = off.z
        if (!(dist > 0.01f)) return false;
        const float l = tanf(fov[e][0]), r = tanf(fov[e][1]), u = tanf(fov[e][2]), d = tanf(fov[e][3]);
        if (!(r > l) || !(u > d)) return false;
        x0 = fminf(x0, off[e][0] + l * dist); x1 = fmaxf(x1, off[e][0] + r * dist); y0 = fminf(y0, off[e][1] + d * dist); y1 = fmaxf(y1, off[e][1] + u * dist); }
    const float c[3] = {0.5f * (x0 + x1), 0.5f * (y0 + y1), -D}; float cw[3]; rot(q, c, cw);
    pos[0] = p[0][0] + cw[0]; pos[1] = p[0][1] + cw[1]; pos[2] = p[0][2] + cw[2];
    w = (x1 - x0) * margin; h = (y1 - y0) * margin; return std::isfinite(w) && std::isfinite(h) && w > 0 && h > 0; }
}
