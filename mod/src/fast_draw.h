// 29 Nov (owner: "when drawing fast, the sword has the weird snap rotate for a moment where it seems like 90 degrees rather than the proper
// orientation in my hand"; then: "PUT IT IN ONLY FOR FAST DRAWS").
// What was there (not changed for an ordinary draw): on the rail the blade keeps the scabbard's orientation; the moment it is free the katana sits in
// the hand the way it lay in the scabbard when the hilt was taken (the grab's lock carried by the controller) and turns to the calibrated drawn grip
// over 0.25 s. A slow draw leaves the hand along the scabbard, so that turn reads as the blade coming round. On a fast draw the hand has already
// swung: for that quarter second the blade stands up to 90 degrees off the grip.
// For a FAST draw only: the blade turns toward the calibrated grip while it comes out (about the fist's place on the hilt, by how far it is out), and
// when it comes free the grip is the calibrated one at once - what is left is the existing 0.18 s ease from the rail to the hand.
// Pure rule, self-tested (tools/fast_draw_test.cpp). The glue is in gotvr.cpp: the game thread steps Sys and publishes the weight and the grip's
// rotation, the pose job turns the blade.
#pragma once
#include <cmath>
namespace fast_draw {
struct Cfg {
    float fastCmS = 150.0f;    // the blade leaving the scabbard at this speed or more is a fast draw (0 = never: everything as before)
    float slowCmS = 60.0f;     // under this for slowHoldS it is an ordinary draw again
    float slowHoldS = 0.15f;
    float turnS = 0.07f;       // the weight never moves faster than a full turn in this long (no step when the draw is recognised late)
};
inline float smooth(float x) { x = x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; return x * x * (3.0f - 2.0f * x); }
struct Sys {
    bool fast = false, prevOk = false; float prevOut = 0.0f, slowFor = 0.0f, w = 0.0f, peakCmS = 0.0f;
    void reset() { fast = false; prevOk = false; prevOut = slowFor = w = peakCmS = 0.0f; }
    // held: the right hand has the hilt (the blade may still be in). drawing: the blade is on the rail, held, coming out.
    // outCm: how far it is out. freeCm: where it can first come free.
    // Returns the weight of the turn toward the grip (0 = on the rail as always, 1 = the grip's orientation).
    float step(bool held, bool drawing, float outCm, float freeCm, float dt, const Cfg &c) {
        if (!held || !(c.fastCmS > 0.0f) || !std::isfinite(outCm) || !std::isfinite(dt) || !(dt > 0.0f)) { reset(); return 0.0f; }
        const float v = prevOk ? (outCm - prevOut) / dt : 0.0f; prevOut = outCm; prevOk = true;   // signed: a blade pushed back in is never fast
        if (!drawing) { fast = false; slowFor = w = peakCmS = 0.0f; return 0.0f; }   // the hilt held, the blade still in: only its place is followed, so the first tick out has a speed
        if (v >= c.fastCmS) { fast = true; slowFor = 0.0f; }
        else if (fast && v < c.slowCmS) { slowFor += dt; if (slowFor >= c.slowHoldS) fast = false; }
        else slowFor = 0.0f;
        if (fast && v > peakCmS) peakCmS = v;
        const float tgt = fast && freeCm > 1.0f ? smooth(outCm / freeCm) : 0.0f;
        const float lim = c.turnS > 1e-3f ? dt / c.turnS : 1.0f, d = tgt - w;
        w += d > lim ? lim : d < -lim ? -lim : d;
        return w;
    }
};
// The blade's pose on the rail (row-major rotation R, place t) turned by Rp about the fixed point P (the fist's place on the hilt):
// the hilt stays in the fist, the blade swings out of the scabbard's line.
inline void pivotTurn(const float *R, const float *t, const float *Rp, const float *P, float *Ro, float *to) {
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) Ro[r * 3 + c] = Rp[r * 3] * R[c] + Rp[r * 3 + 1] * R[3 + c] + Rp[r * 3 + 2] * R[6 + c];
    const float d[3] = {t[0] - P[0], t[1] - P[1], t[2] - P[2]};
    for (int r = 0; r < 3; r++) to[r] = P[r] + Rp[r * 3] * d[0] + Rp[r * 3 + 1] * d[1] + Rp[r * 3 + 2] * d[2];
}
} // namespace fast_draw
