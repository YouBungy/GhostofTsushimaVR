#pragma once
#include <cmath>
// 30 Nov (owner: "I noticed the bow had the same bending issue even when off the horse ... FIX IT"). His gotvr_bow_draw.txt held a half-bow
// "fully drawn" pose learned on 29 Nov at 20:05 in the saddle, 390 ms after the rein follower had put four of the BOW's joints (0, 1, 4, 8) over the
// saddle as rein ends: the grip joint 81.3 cm from its rest place, the limb base beside it 80.9 cm, the string 80.9 cm "back" - 46 cm of that along the
// bow. The rein follower no longer touches the bow (8598e12), but the saved pose stayed and bent the lower limb on every half-bow draw since, on foot too.
// A learned full draw is believed only when it can be a drawn bow (model units; u = units per cm):
//   1  the grip (joint 0) is where it is at rest (1 cm)
//   2  the string's own joints are the ones that moved furthest, and they moved `back` (2 cm) - `back` is how far the string joint was from its rest
//   3  no other joint moved more than three quarters as far as the string (a limb tip comes in about half as far as the nock goes back)
//   4  no other joint moved further than twice its own distance from the grip, + 1 cm (a limb turns about the grip; it is not carried away) - and no
//      joint that rests within 12 cm of the grip did, however far it moved (the string rests 23 cm from it)
//   5  the string went back ACROSS the bow: no more than 40 % of its move is along the line from limb tip to limb tip (the two joints furthest apart
//      at rest; the owner's long bow: 14 %, the bad half bow: 57 %)
// why() returns 0 for a pose that passes, else the number of the first rule broken (joint / cm say which joint and how far it moved).
namespace bow_full_check {
inline float dist(const float *a, const float *b) { const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2]; return std::sqrt(x * x + y * y + z * z); }
inline int why(const float (*rest)[16], const float (*full)[16], int cnt, float backCm, float u, int *joint = nullptr, float *cm = nullptr) {
    auto say = [&](int r, int j, float c) { if (joint) *joint = j; if (cm) *cm = c; return r; };
    if (!rest || !full || cnt < 2 || cnt > 64 || !(u > 0.0f) || !(backCm > 1.0f) || !std::isfinite(backCm)) return say(2, -1, 0.0f);
    float mv[64], top = 0.0f; int topJ = 0;
    for (int q = 0; q < cnt; q++) { mv[q] = dist(rest[q] + 12, full[q] + 12) / u; if (!std::isfinite(mv[q])) return say(2, q, 0.0f); if (q > 0 && mv[q] > top) { top = mv[q]; topJ = q; } }
    if (mv[0] > 1.0f) return say(1, 0, mv[0]);
    if (std::fabs(top - backCm) > 2.0f) return say(2, topJ, top);
    int ta = 0, tb = 1; float widest = -1.0f; for (int a = 0; a < cnt; a++) for (int b = a + 1; b < cnt; b++) { const float d = dist(rest[a] + 12, rest[b] + 12); if (d > widest) { widest = d; ta = a; tb = b; } }
    float ln[3] = {rest[tb][12] - rest[ta][12], rest[tb][13] - rest[ta][13], rest[tb][14] - rest[ta][14]}; const float ll = std::sqrt(ln[0] * ln[0] + ln[1] * ln[1] + ln[2] * ln[2]);
    for (int q = 1; q < cnt; q++) { const float fromGrip = dist(rest[q] + 12, rest[0] + 12) / u; const bool str = mv[q] >= backCm - 2.0f;   // the string itself
        if (!str && mv[q] > 0.75f * backCm) return say(3, q, mv[q]);
        if ((!str || fromGrip < 12.0f) && mv[q] > 2.0f * fromGrip + 1.0f) return say(4, q, mv[q]);
        if (str && ll > 1e-4f) { const float al = std::fabs((full[q][12] - rest[q][12]) * ln[0] + (full[q][13] - rest[q][13]) * ln[1] + (full[q][14] - rest[q][14]) * ln[2]) / ll / u; if (al > 0.4f * mv[q]) return say(5, q, al); } }
    return 0; }
inline const char *text(int r) { return r == 1 ? "the grip is not where it is at rest" : r == 2 ? "the string's own move does not match the pose" : r == 3 ? "a part of the bow moved nearly as far as the string" : r == 4 ? "a part of the bow moved further than a limb can turn about the grip" : r == 5 ? "the string went along the bow, not back across it" : "it can be a drawn bow"; }
}
