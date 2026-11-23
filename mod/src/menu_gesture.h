#pragma once
#include <cstdint>
#include <cmath>
// 0.22.244 (owner, 16 Nov: "make it so holding down both grips and both triggers for two seconds while unarmed and hands in front of face can also be
// used to open the menu"; "an option in the launcher, off by default"). menu_gesture (gotvr.ini [gotvr], 0) / menu_gesture_hold_ms (2000).
// Both fists closed (grip and trigger of each hand past 0.6) with nothing in either hand and both hands in front of your face, held for the hold
// time, press the game's menu button once (200 ms). It fires once per hold: every grip and trigger must be let go before it can fire again, and
// the clock starts afresh whenever a hand leaves the zone or takes something. The left menu button works as before.
// 0.22.277 (owner, 17 Nov): the combination is now the LEFT TRIGGER + the left upper button (Quest Y; the selected controller's equivalent) held for the
// hold time with nothing in either hand - no grips, no hands-in-front zone (vrinput.h). inFront() stays for its self-test; Hold is unchanged
namespace menu_gesture {
// OpenXR LOCAL space: x right, y up, -z forward, metres; q = x y z w. In front of the face: 8 .. 65 cm ahead of the head along where it looks
// (levelled), at most 35 cm to either side, from 35 cm below the eyes to 25 cm above them.
inline bool inFront(const float *headP, const float *headQ, const float *handP) {
    const float x = headQ[0], y = headQ[1], z = headQ[2], w = headQ[3];
    float fx = -2.0f * (x * z + w * y), fz = -(1.0f - 2.0f * (x * x + y * y));
    const float fl = std::sqrt(fx * fx + fz * fz); if (!(fl > 0.2f)) return false;   // looking straight up or down: no level forward
    fx /= fl; fz /= fl;
    const float dx = handP[0] - headP[0], dy = handP[1] - headP[1], dz = handP[2] - headP[2];
    const float ahead = dx * fx + dz * fz, side = dx * -fz + dz * fx;
    return ahead >= 0.08f && ahead <= 0.65f && std::fabs(side) <= 0.35f && dy >= -0.35f && dy <= 0.25f;
}
struct Hold {
    uint64_t from = 0, pressUntil = 0; bool fired = false; uint32_t fires = 0;
    // all4: the combination held (0.22.277: left trigger + left upper button; was both grips and both triggers). ok: unarmed, both hands in front of the face, tracking valid. Returns true while the menu button is to be held;
    // *started on the poll the hold begins, *edge on the poll it fires.
    bool step(bool all4, bool ok, uint64_t now, uint32_t holdMs, bool *edge = nullptr, bool *started = nullptr) {
        if (edge) *edge = false; if (started) *started = false;
        if (!all4) { from = 0; fired = false; }
        else if (!ok) { if (!fired) from = 0; }
        else if (!fired) {
            if (!from) { from = now; if (started) *started = true; }
            if (now - from >= holdMs) { fired = true; pressUntil = now + 200; ++fires; if (edge) *edge = true; }
        }
        return pressUntil && now < pressUntil;
    }
    float progress(uint64_t now, uint32_t holdMs) const { if (!from || fired || !holdMs) return 0.0f; const float p = (float)(now - from) / (float)holdMs; return p > 1.0f ? 1.0f : p; }
};
// Native cinematics own the body, so their pause chord does not depend on VR
// equipment. Keep this separate from the ordinary gameplay/unarmed gesture.
struct Cinematic {
    Hold hold{};uint64_t sampleAt=0;bool owns=false;
    void reset(){hold={};sampleAt=0;owns=false;}
    void context(bool active,uint64_t now){
        if(!active||now<sampleAt||(sampleAt&&now-sampleAt>=250))reset();
        sampleAt=active?now:0;
    }
    bool step(bool enabled,bool upper,float trigger,uint64_t now,uint32_t holdMs,bool &consume){
        consume=false;
        if(!enabled){reset();return false;}
        if(!upper&&trigger<.15f){hold={};owns=false;}
        const bool chord=upper&&trigger>.6f;
        if(chord)owns=true;
        // Once fired, a partial release cannot rearm the chord. Both inputs
        // must be released; while owned neither Y nor LT reaches a prompt.
        const bool press=hold.step(chord||(owns&&hold.fired),chord,now,holdMs);
        consume=owns;return press;
    }
};
inline bool selfTest() {
    bool ok = true;
    const float head[3] = {0.0f, 1.6f, 0.0f}, qI[4] = {0, 0, 0, 1};
    { const float a[3] = {0.1f, 1.5f, -0.35f}, b[3] = {0.1f, 1.5f, 0.35f}, c[3] = {0.6f, 1.5f, -0.35f}, d[3] = {0.0f, 1.0f, -0.35f}, e[3] = {0.0f, 1.6f, -0.9f};
      ok &= inFront(head, qI, a) && !inFront(head, qI, b) && !inFront(head, qI, c) && !inFront(head, qI, d) && !inFront(head, qI, e); }
    {   // the head turned 90 degrees to the left (about +y): forward is -x
        const float s = 0.70710678f, qL[4] = {0, s, 0, s}; const float a[3] = {-0.35f, 1.5f, 0.0f}, b[3] = {0.0f, 1.5f, -0.35f};
        ok &= inFront(head, qL, a) && !inFront(head, qL, b); }
    { Hold h; bool e = false; uint64_t t = 1000; bool press = false; int edges = 0;
      for (; t < 2990; t += 10) { press = h.step(true, true, t, 2000, &e); ok &= !press && !e; }   // under two seconds: nothing
      for (; t < 3300; t += 10) { press = h.step(true, true, t, 2000, &e); if (e) edges++; if (t >= 3000 && t < 3200) ok &= press; }
      ok &= edges == 1 && !h.step(true, true, 3300, 2000, &e);   // one press of 200 ms
      for (; t < 9000; t += 10) { h.step(true, true, t, 2000, &e); if (e) edges++; } ok &= edges == 1;   // held on: never again
      h.step(false, true, t, 2000, &e); t += 10; for (uint64_t u = t; u < t + 2100; u += 10) { h.step(true, true, u, 2000, &e); if (e) edges++; } ok &= edges == 2; }   // let go, held again: once more
    { Hold h; bool e = false; int edges = 0; uint64_t t = 1000;
      for (; t < 2500; t += 10) h.step(true, true, t, 2000, &e);
      h.step(true, false, t, 2000, &e); t += 10;   // a hand left the zone: the clock starts afresh
      for (; t < 4000; t += 10) { h.step(true, true, t, 2000, &e); if (e) edges++; } ok &= edges == 0;
      for (; t < 4600; t += 10) { h.step(true, true, t, 2000, &e); if (e) edges++; } ok &= edges == 1; }
    { Hold h; bool e = false; int edges = 0; for (uint64_t t = 1000; t < 6000; t += 10) { h.step(true, false, t, 2000, &e); if (e) edges++; } ok &= edges == 0; }   // armed / hands down: never
    return ok;
}
}
