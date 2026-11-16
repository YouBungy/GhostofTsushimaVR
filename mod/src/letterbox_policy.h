// GoTVR 0.22.226: the game's own cutscene letterbox, made larger (owner 2026-11-12: "could we increase the black bar size? They aren't
// really noticeable" ... "make the letterbox bars bigger by 1.5x"; "I asked if you could change the game's bars, not draw your own").
// The engine sets the main camera's rect (l, b, r, t in -1..1; camera +0x6A4) through one routine: (-1,-1,1,1) normally,
// (-1,-0.758,1,0.758) in a letterboxed shot - each bar 12.1 % of the picture's height. scale() returns that rect with each bar k times as
// tall. Only a letterbox is touched: full width, a bar at the top and / or the bottom. A cutscene without bars has no such rect and
// is left exactly as it is.
#pragma once
#include <cmath>
namespace letterbox {
// in / out: l, b, r, t. true = out is a changed rect; false = out is a copy of in (not a letterbox, k <= 1, bad numbers)
inline bool scale(const float in[4], float k, float out[4], float minVisible = 0.40f) {
    for (int i = 0; i < 4; i++) out[i] = in[i];
    if (!(k > 1.0f) || !std::isfinite(k)) return false;
    for (int i = 0; i < 4; i++) if (!std::isfinite(in[i])) return false;
    if (in[0] > -0.999f || in[2] < 0.999f) return false;                     // not the full width: some other rect
    const float barB = in[1] + 1.0f, barT = 1.0f - in[3];                     // the bars' heights (the whole picture is 2 tall)
    if (barB < -0.001f || barT < -0.001f || in[3] <= in[1]) return false;     // outside -1..1 or upside down
    if (barB < 0.002f && barT < 0.002f) return false;                         // no bars: not a letterboxed shot
    float nb = (barB > 0 ? barB : 0) * k, nt = (barT > 0 ? barT : 0) * k;
    const float most = 2.0f * (1.0f - (minVisible < 0.1f ? 0.1f : minVisible > 0.9f ? 0.9f : minVisible));   // at least minVisible of the height stays picture
    if (nb + nt > most) { const float f = most / (nb + nt); nb *= f; nt *= f; }
    if (nb < barB) nb = barB; if (nt < barT) nt = barT;                       // never smaller than the game's own
    out[1] = -1.0f + nb; out[3] = 1.0f - nt; return true;
}
} // namespace letterbox
