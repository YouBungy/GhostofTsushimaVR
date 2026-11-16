// rigidmv.h - 0.22.77 controller-rigid motion vectors for the player's own arms, hands and held items (docs/AFW_REVIEW_0_22_76.md 1).
//
// Measured (0.22.76 simulator, walking with the head still): the pixels within 1 m (the hands / forearms) carry the game's |mv| ~200 px while standing
// still gives 0.2 px - the velocity pass sees their previous world position == the current one (everything the mod poses), so they move as if fixed in
// the world while Jin walks. Whatever the cause, the mod knows exactly where each arm joint was: its world matrix this render and at this eye's
// previous render. For a pixel on a segment (depth nearer than ~1.2 m, inside the capsule of an upper arm / forearm / hand):
//   p_prev = p_now * J_now^-1 * J_prev      (row vectors, as the engine: translation in row 3)
// and its vector is that point reprojected with this eye's own previous camera - the exact motion over whatever this eye's history spans, nothing
// summed or doubled. The engine's matrices: clip = (p - pos) * VPrel (camera-relative, row vector; +0x470 / +0x550 now, +0x3C0 / +0x560 at this eye's
// previous render). The result is the same clip -> previous clip 4 x 4 the engine keeps at +0x2C0, one per segment, folded into the velocity pass's
// three float4 (mvfix camMotion). With J_prev == J_now it IS the engine's own reprojection - the self-check on the simulator.
#pragma once
#include <cmath>
#include <cstring>
namespace rigid {
enum { kSeg = 14 };   // left / right: upper arm, forearm, hand (+ 10 cm on); the torso (hips -> neck); thigh / shin left and right; the held katana (guard -> tip); 0.22.115 the held throwable, left / right hand
struct Set { bool ok = false; int n = 0; float iv[16]; float a[kSeg][4], b[kSeg][4], c[kSeg][12]; float dMin = 0; };   // a / b: segment ends (camera-relative), a[3] radius; dMin: reversed-Z depth nearer than the range
static inline void mul4(const double *A, const double *B, double *O) { double t[16]; for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) { double s = 0; for (int k = 0; k < 4; k++) s += A[r * 4 + k] * B[k * 4 + c]; t[r * 4 + c] = s; } memcpy(O, t, sizeof t); }
static inline bool inv4(const double *m, double *o) {   // general 4 x 4 inverse (cofactors)
    double inv[16];
    inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
    const double det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12]; if (!(fabs(det) > 1e-30)) return false;
    for (int i = 0; i < 16; i++) o[i] = inv[i] / det; return true; }
// the clip -> previous clip 4 x 4 (rows) folded into the velocity pass's 12 floats - the same fold as mvfix::rep400From2C0 (the game's Cam_TemporalUpdate tail)
static inline void fold(const double *r, float *c) {
    double m[4][4]; for (int k = 0; k < 4; k++) { m[0][k] = 2.0 * r[k]; m[1][k] = -2.0 * r[4 + k]; m[2][k] = r[8 + k]; m[3][k] = -r[k] + r[4 + k] + r[12 + k]; }
    for (int i = 0; i < 4; i++) { c[i] = (float)(0.5 * m[i][0] + 0.5 * m[i][3]); c[4 + i] = (float)(-0.5 * m[i][1] + 0.5 * m[i][3]); c[8 + i] = (float)m[i][3]; } }
// the reprojection of a point that moves with joint J (J_now -> J_prev) between this render (VPn, posN) and this eye's previous one (VPp, posP);
// J_now == J_prev gives the static world's own reprojection
static inline bool reproject(const float *VPn, const float *posN, const float *VPp, const float *posP, const float *Jn, const float *Jp, double *r) {
    double vn[16], vp[16], ivn[16], jn[16], jp[16], ijn[16], H[16];
    for (int i = 0; i < 16; i++) { vn[i] = VPn[i]; vp[i] = VPp[i]; jn[i] = Jn[i]; jp[i] = Jp[i]; }
    if (!inv4(vn, ivn) || !inv4(jn, ijn)) return false;
    mul4(ijn, jp, H);   // row vectors: p_prev = p_now * H (absolute world)
    // camera-relative: q = p - posN; p_prev - posP = q * R + (posN * R + t - posP) - the large absolute positions cancel in double
    double M[16] = {H[0], H[1], H[2], 0, H[4], H[5], H[6], 0, H[8], H[9], H[10], 0, 0, 0, 0, 1};
    for (int c = 0; c < 3; c++) M[12 + c] = (double)posN[0] * H[c] + (double)posN[1] * H[4 + c] + (double)posN[2] * H[8 + c] + H[12 + c] - (double)posP[c];
    double t[16]; mul4(ivn, M, t); mul4(t, vp, r); return true; }
// the distance of a point from a capsule's axis segment (a -> b), over its radius (< 1 inside)
static inline float capsule(const float *p, const float *a, const float *b) {
    const float ab[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, ap[3] = {p[0] - a[0], p[1] - a[1], p[2] - a[2]}; const float L = ab[0] * ab[0] + ab[1] * ab[1] + ab[2] * ab[2];
    float k = L > 1e-12f ? (ap[0] * ab[0] + ap[1] * ab[1] + ap[2] * ab[2]) / L : 0.0f; k = k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k;
    const float d[3] = {ap[0] - ab[0] * k, ap[1] - ab[1] * k, ap[2] - ab[2] * k}; return sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / (a[3] > 1e-6f ? a[3] : 1e-6f); }
// a pixel (u, v in [0, 1], v down; reversed-Z d) -> camera-relative point through the inverse of VPn (rows iv)
static inline bool unproject(const float *iv, float u, float v, float d, float *q) {
    const float x = 2.0f * u - 1.0f, y = 1.0f - 2.0f * v; float o[4]; for (int c = 0; c < 4; c++) o[c] = x * iv[c] + y * iv[4 + c] + d * iv[8 + c] + iv[12 + c];
    if (!(fabsf(o[3]) > 1e-12f)) return false; q[0] = o[0] / o[3]; q[1] = o[1] / o[3]; q[2] = o[2] / o[3]; return true; }
// which segment a pixel belongs to (-1: none) - the shader does the same per pixel
static inline int pick(const Set &s, float u, float v, float d) {
    if (!s.ok || !(d > s.dMin)) return -1; float q[3]; if (!unproject(s.iv, u, v, d, q)) return -1;
    int best = -1; float bk = 1.0f; for (int i = 0; i < s.n && i < kSeg; i++) { const float k = capsule(q, s.a[i], s.b[i]); if (k < bk) { bk = k; best = i; } } return best; }
} // namespace rigid
