#pragma once
#include <cmath>
#include <cstring>

// The particle system's camera space, without the head's roll.
//
// Native 0x74F1F0 (the particle manager's per-tick global update, one caller: 0x74E651) copies the
// camera's world rows at camera+0x850..+0x88F into the start of the particle global constant block
// (SPsysGlobal.SCoordSpace, cb8 of the particle compute shaders) and derives the rest of that block
// from them. Whether the affected smoke/fog uses this block for its sprite basis still needs
// an effect-specific live comparison. In VR the mod writes the EYE camera here
// (cull_follows_head, BUG-35), including roll. The candidate remains default off.
//
// Rows are the game's: forward 0..2, left 4..6, up 8..10, position 12..14; the world is Z up.
// upright() keeps forward and position exactly and rebuilds left / up about the world's up, i.e. the
// same view with the roll taken out. Near straight up / down the roll is not defined: the original
// basis is blended back in there, so nothing snaps while looking up at falling leaves.
namespace particle_basis {
inline float dot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float len3(const float *a) { return std::sqrt(dot3(a, a)); }
// in / out: 16 floats (four rows of four). Returns false (out = in) when the input is not a usable basis.
inline bool upright(const float *in, float *out, float *rollDeg = nullptr) {
    std::memcpy(out, in, 64); if (rollDeg) *rollDeg = 0;
    const float fl = len3(in), ll = len3(in + 4), ul = len3(in + 8);
    if (!std::isfinite(fl + ll + ul) || fl < 1e-4f || ll < 1e-4f || ul < 1e-4f) return false;
    const float F[3] = {in[0] / fl, in[1] / fl, in[2] / fl}, L0[3] = {in[4] / ll, in[5] / ll, in[6] / ll};
    const float h = std::sqrt(F[0] * F[0] + F[1] * F[1]);            // how far from straight up / down
    if (h < 0.10f) return true;                                      // within ~6 degrees of vertical: as rendered
    const float L1[3] = {-F[1] / h, F[0] / h, 0.0f};                 // world up x forward, level
    const float U1[3] = {F[1] * L1[2] - F[2] * L1[1], F[2] * L1[0] - F[0] * L1[2], F[0] * L1[1] - F[1] * L1[0]};   // forward x left
    const float roll = std::atan2(dot3(L0, U1), dot3(L0, L1));
    if (rollDeg) *rollDeg = roll * 57.2957795f;
    float w = (h - 0.10f) / 0.15f; w = w < 0 ? 0 : w > 1 ? 1 : w; w = w * w * (3 - 2 * w);
    float L[3];
    // Blend the angle about forward, not opposite vectors. Forcing L1 when
    // L0 faces away caused a near-180-degree snap at the vertical cutoff.
    const float retained = roll * (1.0f - w);
    const float c = std::cos(retained), s = std::sin(retained);
    for (int i = 0; i < 3; i++) L[i] = L1[i] * c + U1[i] * s;
    const float U[3] = {F[1] * L[2] - F[2] * L[1], F[2] * L[0] - F[0] * L[2], F[0] * L[1] - F[1] * L[0]};
    for (int i = 0; i < 3; i++) { out[4 + i] = L[i] * ll; out[8 + i] = U[i] * ul; }
    return true;
}
// The temporary substitution around the native update. begin() saves the three rotation rows and
// writes the upright ones; end() puts the saved rows back ONLY if nobody else wrote the camera in
// between (a camera update that landed meanwhile is newer than what was saved and must win).
// Axial candidate: camera-facing cards keep world up through pitch as well as roll.
// The last horizontal heading is retained near the poles; no return to the pitched
// input there. This is particle simulation space only, never the rendered camera.
struct Heading { float x = 1, y = 0; bool valid = false; };
inline bool axial(const float *in, float *out, Heading &heading) {
    std::memcpy(out, in, 64);
    const float fl = len3(in), ll = len3(in + 4), ul = len3(in + 8);
    if (!std::isfinite(fl + ll + ul) || fl < 1e-4f || ll < 1e-4f || ul < 1e-4f) return false;
    const float h = std::hypot(in[0], in[1]);
    if (h / fl > 0.1f) { heading.x = in[0] / h; heading.y = in[1] / h; heading.valid = true; }
    if (!heading.valid) return false;
    out[0] = heading.x * fl; out[1] = heading.y * fl; out[2] = 0;
    out[4] = -heading.y * ll; out[5] = heading.x * ll; out[6] = 0;
    out[8] = out[9] = 0; out[10] = ul;
    return true;
}
struct Swap { float saved[12]{}, written[12]{}; bool active = false; };
inline bool begin(float *rows, Swap &s, float *rollDeg = nullptr, Heading *axialHeading = nullptr) {
    float in[16], out[16]; std::memcpy(in, rows, 64);
    s.active = false; float deg = 0;
    if (axialHeading ? !axial(in, out, *axialHeading) : !upright(in, out, &deg)) return false;
    if (rollDeg) *rollDeg = deg;
    float change = 0; for (int i = 0; i < 12; i++) change = std::fmax(change, std::fabs(out[i] - in[i]));
    if (change <= 1e-5f * len3(in + 4)) return false;   // already level: the camera is not written at all
    std::memcpy(s.saved, in, 48); std::memcpy(s.written, out, 48); std::memcpy(rows, out, 48); s.active = true; return true;
}
inline bool end(float *rows, Swap &s) {
    if (!s.active) return false; s.active = false;
    if (std::memcmp(rows, s.written, 48)) return false;   // rewritten meanwhile: leave the newer camera alone
    std::memcpy(rows, s.saved, 48); return true;
}
}
