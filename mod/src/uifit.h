// 0.19.63 the bow's HUD pieces found in the UI image itself (owner, v66: "you didn't cut the HUD properly (you cut the images like in half), so
// part of the HUD still shows when aiming, and the arrow HUD isn't right"; the 0.19.60 rects were guesses). The UI image is read twice: when
// the bow comes up (before the game's aim HUD fades in - the baseline, only strongly opaque pixels) and 0.9 s later (aiming). What appeared
// is grouped into pieces (8 px cells, gaps up to 2 cells joined): the pieces around the middle are the reticle, the others the arrow type /
// count. Rects in canvas px of a 1920 x 1080 canvas, y up, 0 0 = the middle (as world_ui_*_rect). Pure, self-tested.
#pragma once
#include <stdint.h>
#include <string.h>
#include <vector>
namespace uifit {
struct Grid { std::vector<uint8_t> c; int gw = 0, gh = 0, cell = 8, W = 0, H = 0; };
// alpha at byte offset aOff of 4-byte pixels, rows pitch bytes apart
static inline void grid(const uint8_t *base, uint32_t pitch, int W, int H, int aOff, uint8_t thr, int cell, Grid &g) {
    g.cell = cell; g.W = W; g.H = H; g.gw = (W + cell - 1) / cell; g.gh = (H + cell - 1) / cell; g.c.assign((size_t)g.gw * g.gh, 0);
    for (int y = 0; y < H; y++) { const uint8_t *r = base + (size_t)y * pitch; for (int x = 0; x < W; x++) if (r[x * 4 + aOff] > thr) g.c[(size_t)(y / cell) * g.gw + x / cell] = 1; } }
struct Box { int x0, y0, x1, y1, n; };   // cells, inclusive
static inline std::vector<Box> pieces(const Grid &a, const Grid *base, int join) {
    const int gw = a.gw, gh = a.gh; std::vector<uint8_t> m(a.c.size(), 0); for (size_t i = 0; i < m.size(); i++) m[i] = a.c[i] && !(base && base->c.size() == a.c.size() && base->c[i]);
    std::vector<int> st; std::vector<Box> out; std::vector<uint8_t> seen(m.size(), 0);
    for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const size_t i = (size_t)y * gw + x; if (!m[i] || seen[i]) continue;
        Box b{x, y, x, y, 0}; st.clear(); st.push_back((int)i); seen[i] = 1;
        while (!st.empty()) { const int k = st.back(); st.pop_back(); const int cx = k % gw, cy = k / gw; b.n++; if (cx < b.x0) b.x0 = cx; if (cx > b.x1) b.x1 = cx; if (cy < b.y0) b.y0 = cy; if (cy > b.y1) b.y1 = cy;
            for (int dy = -join; dy <= join; dy++) for (int dx = -join; dx <= join; dx++) { const int nx = cx + dx, ny = cy + dy; if (nx < 0 || ny < 0 || nx >= gw || ny >= gh) continue;
                const size_t j = (size_t)ny * gw + nx; if (m[j] && !seen[j]) { seen[j] = 1; st.push_back((int)j); } } }
        out.push_back(b); }
    return out; }
static inline void toRect(const Grid &g, const Box &b, float *r) {   // cells -> canvas rect (1 cell margin)
    const float x0 = (float)((b.x0 - 1) * g.cell), x1 = (float)((b.x1 + 2) * g.cell), y0 = (float)((b.y0 - 1) * g.cell), y1 = (float)((b.y1 + 2) * g.cell);
    const float sx = 1920.0f / g.W, sy = 1080.0f / g.H; r[0] = x0 * sx - 960.0f; r[2] = (x1 - x0) * sx; r[1] = 540.0f - y1 * sy; r[3] = (y1 - y0) * sy; }
// ret: the pieces whose middle is within 9 % of the width of the image's middle (and not wider than 40 % of it), joined; then by side:
// right (middle past 60 % of the width) = the arrow type / count, left (before 40 %) = the bow type; pieces under 3 cells ignored (specks).
// 0.19.64 (v67: the game's aim HUD is a reticle, a bow panel at the bottom LEFT and an arrow panel at the bottom RIGHT - 0.19.63 joined both
// panels into one strip the width of the screen)
// 0.19.65 (owner, v68: "I don't want you to say 'arrows' at the top, just have the PNG of the types"): ammoAll = the whole right panel (cut from the HUD),
// ammo = its pieces that are not a title bar (a piece 3+ times as wide as tall) - what is shown
static inline void fitBow(const Grid &aim, const Grid &base, float *ret, bool &okRet, float *ammo, bool &okAmmo, int *nPieces = nullptr, float *bowT = nullptr, bool *okBowT = nullptr, float *ammoAll = nullptr, bool *okAll = nullptr) {
    okRet = okAmmo = false; if (okBowT) *okBowT = false; const std::vector<Box> P = pieces(aim, &base, 2); if (nPieces) *nPieces = (int)P.size();
    Box R{1 << 30, 1 << 30, -1, -1, 0}, A{1 << 30, 1 << 30, -1, -1, 0}, L{1 << 30, 1 << 30, -1, -1, 0}, AA{1 << 30, 1 << 30, -1, -1, 0}; if (okAll) *okAll = false; const float mx = aim.gw * 0.5f, my = aim.gh * 0.5f;
    for (const Box &b : P) { if (b.n < 3) continue; const float cx = (b.x0 + b.x1 + 1) * 0.5f, cy = (b.y0 + b.y1 + 1) * 0.5f;
        const bool mid = (cx - mx) * (cx - mx) + (cy - my) * (cy - my) < (0.09f * aim.gw) * (0.09f * aim.gw) && (b.x1 - b.x0 + 1) < 0.4f * aim.gw;
        Box *T = mid ? &R : cy < 0.62f * aim.gh ? nullptr : cx > 0.6f * aim.gw ? &A : cx < 0.4f * aim.gw ? &L : nullptr; if (!T) continue;   // 0.19.65 the panels: bottom corners only (v68: a left-side text joined the bow panel)
        if (T == &A) { if (b.x0 < AA.x0) AA.x0 = b.x0; if (b.y0 < AA.y0) AA.y0 = b.y0; if (b.x1 > AA.x1) AA.x1 = b.x1; if (b.y1 > AA.y1) AA.y1 = b.y1; AA.n += b.n;
            if ((b.x1 - b.x0 + 1) >= 3 * (b.y1 - b.y0 + 1)) continue; }   // a title bar: cut, not shown
        if (b.x0 < T->x0) T->x0 = b.x0; if (b.y0 < T->y0) T->y0 = b.y0; if (b.x1 > T->x1) T->x1 = b.x1; if (b.y1 > T->y1) T->y1 = b.y1; T->n += b.n; }
    if (R.n) { toRect(aim, R, ret); okRet = true; } if (A.n) { toRect(aim, A, ammo); okAmmo = true; } if (L.n && bowT && okBowT) { toRect(aim, L, bowT); *okBowT = true; } if (AA.n && ammoAll && okAll) { toRect(aim, AA, ammoAll); *okAll = true; } }
static inline bool selfTest() {
    const int W = 1920, H = 1080; std::vector<uint8_t> b0((size_t)W * H * 4, 0), b1;
    auto fill = [&](std::vector<uint8_t> &im, int x0, int y0, int x1, int y1, uint8_t a) { for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) im[((size_t)y * W + x) * 4 + 3] = a; };
    fill(b0, 60, 980, 400, 1010, 255);                                   // the health bar, always there
    fill(b0, 1520, 900, 1800, 1000, 60);                                 // the arrow widget only faintly fading in at the first read
    b1 = b0; fill(b1, 1520, 900, 1800, 1000, 255);                       // ... fully there while aiming
    fill(b1, 100, 860, 380, 1000, 255);                                  // 0.19.64 the bow panel, bottom left, appears too
    fill(b1, 80, 400, 500, 440, 255);                                    // 0.19.65 a text on the left, mid height, appears too - not a panel
    fill(b1, 1480, 840, 1820, 870, 255);                                 // 0.19.65 the right panel's title bar ("ARROW"): cut, not shown
    for (int k = 0; k < 4; k++) { const int cx = 960 + (k == 0 ? -80 : k == 1 ? 70 : 0), cy = 540 + (k == 2 ? -80 : k == 3 ? 70 : 0); fill(b1, cx - 6, cy - 6, cx + 10, cy + 10, 255); }   // the reticle: 4 ticks around the middle
    Grid g0, g1; grid(b0.data(), W * 4, W, H, 3, 128, 8, g0); grid(b1.data(), W * 4, W, H, 3, 24, 8, g1);
    float r[4], a[4], l[4], aa[4]; bool okR, okA, okL = false, okAA = false; int np = 0; fitBow(g1, g0, r, okR, a, okA, &np, l, &okL, aa, &okAA);
    bool ok = okR && okA && okL && okAA;
    ok &= aa[1] + aa[3] >= 540 - 840 && a[1] + a[3] < 540 - 870 + 20;                          // the whole panel takes the title, the shown part not
    ok &= l[0] <= 100 - 960 && l[0] + l[2] >= 380 - 960 && l[2] < 330;                          // the bow panel on its own (canvas x -860 .. -580)
    ok &= r[0] <= -86 && r[0] + r[2] >= 80 && r[2] < 260;                                         // the reticle box takes all 4 ticks, not much more
    ok &= r[1] <= -80 && r[1] + r[3] >= 86 && r[3] < 260;
    ok &= a[0] <= 1520 - 960 && a[0] + a[2] >= 1800 - 960 && a[2] < 330;                          // the arrow widget, whole (canvas: x 560..840)
    ok &= a[1] <= 540 - 1000 && a[1] + a[3] >= 540 - 900 && a[3] < 140;                           // y up: -460 .. -360
    // nothing new: nothing found
    Grid g2; grid(b0.data(), W * 4, W, H, 3, 24, 8, g2); float r2[4], a2[4]; bool o1, o2; fitBow(g0, g0, r2, o1, a2, o2); ok &= !o1 && !o2;
    return ok; }
} // namespace uifit
