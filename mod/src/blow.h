// blow.h - GoTVR 0.22.65: the blowgun in VR - raised to the mouth, a breath on the right trigger, let go to shoot. Pure, self-tested.
// docs/BLOWGUN_BRIEF.md §4 / §5, with the flat research of 0.22.65 (docs/research/blowgun-r0-r2.md):
//  - with L2 held (aim) the game's R2 is a hold: pressed it launches the breath action (0xA47F37DD7976B897), let go after long enough it shoots
//    (0xA47F37DD79565AA6) - a 500 ms hold shot, a 150 ms one shot nothing and dropped the aim
//  - the dart is the player arrow class (33), launched through AIM_AT_TARGET (a type-2 target), ~90 m/s; poison darts are inventory item 9
// The owner: "bring the blowgun to the mouth and shoot by holding then pressing the right trigger; switch darts like arrows; a little weight".
#pragma once
#include <cmath>
#include <cstdint>

namespace blow {
typedef unsigned long long u64;
struct Cfg {
    float mouthCm = 8.0f, leaveCm = 12.0f, mouthDeg = 35.0f, leaveDeg = 40.0f;   // the mouthpiece at the mouth, the tube along the head's forward
    float breathSpeed = 2.8f, breathMin = 0.6f, resist = 0.4f;                  // full breaths a second at empty, the share a shot needs, the slow-down toward full
    float trigOn = 0.6f, trigOff = 0.4f; int reloadMs = 600, minHoldMs = 400;    // minHoldMs: the game's own R2 hold before a release shoots (flat: 150 no, 500 yes)
    float stickOn = 0.6f, stickOff = 0.35f; };
struct In {
    float mouth[3] = {0, 0, 0}, headFwd[3] = {0, 0, -1}, mouthpiece[3] = {0, 0, 0}, tubeAxis[3] = {0, 0, -1};   // metres, room space; tubeAxis: mouthpiece -> muzzle
    float rTrig = 0.0f; float rStick[2] = {0, 0}; int darts = -1; bool held = false, allowed = false, gameReloading = false; float dt = 0.0f; u64 t = 0; };
struct Out { bool aimHold = false, rtHold = false, fire = false, aimRestart = false; bool tapAmmo[4] = {false, false, false, false}; float breath = 0.0f, hum = 0.0f; float pulseL = 0.0f, pulseR = 0.0f; const char *ev = ""; };
struct Sys {
    bool atMouth = false, breathing = false, trigWas = false, stickArmed = true; float breath = 0.0f; u64 breathAt = 0, firedAt = 0;
    static float len(const float *v) { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
    void step(const In &in, const Cfg &c, Out &o) {
        o = Out{};
        const bool trig = in.rTrig > (trigWas ? c.trigOff : c.trigOn); const bool press = trig && !trigWas; trigWas = trig;
        if (!in.held || !in.allowed) { atMouth = false; breathing = false; breath = 0.0f; return; }
        const float d[3] = {in.mouthpiece[0] - in.mouth[0], in.mouthpiece[1] - in.mouth[1], in.mouthpiece[2] - in.mouth[2]}; const float dist = len(d) * 100.0f;
        const float la = len(in.tubeAxis), lf = len(in.headFwd); float deg = 180.0f;
        if (la > 1e-4f && lf > 1e-4f) { float k = (in.tubeAxis[0] * in.headFwd[0] + in.tubeAxis[1] * in.headFwd[1] + in.tubeAxis[2] * in.headFwd[2]) / (la * lf); k = k > 1 ? 1 : k < -1 ? -1 : k; deg = acosf(k) * 57.2957795f; }
        const bool was = atMouth; if (!atMouth && dist <= c.mouthCm && deg <= c.mouthDeg) atMouth = true; else if (atMouth && (dist > c.leaveCm || deg > c.leaveDeg)) atMouth = false;
        if (atMouth && !was) { o.pulseL = 0.15f; o.ev = "the blowgun at your mouth - aiming"; }
        if (!atMouth) { if (breathing) { breathing = false; breath = 0.0f; o.ev = "the blowgun left the mouth - the breath let go"; } return; }
        o.aimHold = true;
        // the right stick's four directions: the game's ammo switch (face buttons Y / A / X / B), as the bow's
        { const float sx = in.rStick[0], sy = in.rStick[1], m = fabsf(sx) > fabsf(sy) ? fabsf(sx) : fabsf(sy);
          if (m < c.stickOff) stickArmed = true; else if (stickArmed && m > c.stickOn && !breathing) { stickArmed = false; const int dir = fabsf(sy) >= fabsf(sx) ? (sy > 0 ? 0 : 1) : (sx < 0 ? 2 : 3); o.tapAmmo[dir] = true; o.ev = "dart switch"; } }
        const bool ready = in.darts != 0 && !in.gameReloading && (firedAt == 0 || in.t >= firedAt + (u64)c.reloadMs);
        if (!breathing && press && ready) { breathing = true; breath = 0.0f; breathAt = in.t; o.pulseR = 0.2f; o.ev = "breath in"; }
        if (breathing) {
            if (trig) { breath += in.dt * c.breathSpeed * (1.0f - c.resist * breath); if (breath > 1.0f) breath = 1.0f; o.rtHold = true; }
            else {   // let go: a shot with enough breath (and the game's own hold), else the breath is let out and the game's aim taken again
                breathing = false; o.breath = breath;   // the log shows the breath that was let go
                if (breath >= c.breathMin && in.t - breathAt >= (u64)c.minHoldMs) { o.fire = true; firedAt = in.t; o.pulseR = 0.7f; o.pulseL = 0.4f; o.ev = "shot"; }
                else { o.aimRestart = true; o.pulseR = 0.1f; o.ev = "the breath let out - no shot"; }
                breath = 0.0f; } }
        if (!o.fire && !o.aimRestart) o.breath = breath; o.hum = breathing ? 0.05f + 0.35f * breath : 0.0f; }
};

// 0.22.112 (owner: "make the bowgun itself rumble a bit (like back and forth but with a tween) when firing, with the longer held it moves a bit faster";
// "have it vibrate a bit when holding down fire (before shooting) too"): how far (cm, + = toward the muzzle) the blowgun and its hand are moved along the
// tube now. The shot: a kick back toward you, then back and forth, eased out over kickMs - faster the fuller the breath was. The breath held: a small
// buzz, eased in, a little stronger and faster as the breath fills. Nothing otherwise
// 0.22.113 (owner: "make the bowgun vibration more natural"): the kick is a struck spring - pushed back toward you, then a damped swing back and forth
// (damping kickZeta: about two visible swings), its rate and size growing with the breath; the held breath's buzz is an uneven tremble (three
// unrelated rates mixed, not one even sine), faster and stronger as the breath fills. A short fade at the end so nothing snaps
struct ShakeCfg { float kickCm = 0.55f, kickCmBreath = 0.45f, kickHz0 = 4.5f, kickHzBreath = 3.5f, kickZeta = 0.28f; int kickMs = 550;
                  float buzzCm0 = 0.04f, buzzCmBreath = 0.12f, buzzRate0 = 1.0f, buzzRateBreath = 0.6f; int buzzInMs = 250; };
static inline float shakeCm(u64 now, u64 shotAt, float shotBreath, bool breathing, float breathNow, u64 breathAt, const ShakeCfg &c = ShakeCfg{}) {
    const float tau = 6.2831853f; auto cl = [](float v) { return v < 0 ? 0.0f : v > 1 ? 1.0f : v; };
    if (shotAt && now >= shotAt && now - shotAt < (u64)c.kickMs) { const float t = (float)(now - shotAt) * 0.001f, b = cl(shotBreath), x = (float)(now - shotAt) / (float)c.kickMs;
        const float hz = c.kickHz0 + c.kickHzBreath * b, w = tau * hz, A = c.kickCm + c.kickCmBreath * b;
        const float wd = w * sqrtf(1.0f - c.kickZeta * c.kickZeta), fade = x < 0.8f ? 1.0f : (1.0f - x) / 0.2f;   // the damped rate; the last 20 % faded to nothing
        return -A * expf(-c.kickZeta * w * t) * sinf(wd * t) * 1.6f * fade; }                                        // back toward you first (1.6: the first swing's peak ~ A)
    if (breathing && now >= breathAt) { const float t = (float)(now - breathAt) * 0.001f, b = cl(breathNow); const float e0 = cl((float)(now - breathAt) / (float)(c.buzzInMs > 0 ? c.buzzInMs : 1)), e = e0 * e0 * (3.0f - 2.0f * e0);
        const float r = c.buzzRate0 + c.buzzRateBreath * b;                                                          // the tremble's rates grow with the breath
        const float n = 0.55f * sinf(tau * 7.3f * r * t + 0.4f) + 0.30f * sinf(tau * 11.9f * r * t + 2.1f) + 0.15f * sinf(tau * 17.7f * r * t + 4.3f);
        return (c.buzzCm0 + c.buzzCmBreath * b) * e * n; }
    return 0.0f; }

// The grip turn (BLOWGUN_BRIEF §2), in the weapon joint's own frame (the bow's joint 639 - the game hangs the blowgun on it, BOW PROPS: the same joints
// for the bow and the blowgun). R1 in the simulator (0.22.65g-l): the tube lies along the bow's SHOOTING axis (bow_axes_639 shooting 1 0 0) - the
// game authored the blowgun to shoot where the bow shoots. (0.22.65h/j tried the limb and the third axis from screenshots that read a tube pointing
// away from the eye as standing up; the orientation sweeps and the BLOW/s "tube as drawn" check settled it: only the shooting axis is vertical in every
// screenshot where it points up or down, and horizontal where it lies across.) So: roll = about the tube, flip = end for end (180 deg about the limb),
// then along = a slide along the tube as turned, up = across it (the turned limb). All through the grip point. Out: the turn (R row-major, t) and the
// tube's direction as turned toward its WHITE end, the muzzle. The owner (simulator, 0.22.65m): "the part that shoots should be the white end, and the
// part Jin grips goes by his mouth ... flipping it 180" - the white end is the joint's -shooting end, so with blowgun_grip_flip 1 (the default now) it
// points where the bow shoots and the dark grip end comes back to the mouth
static inline void gripTurn(const float *limb, const float *shoot, const float *grip /* the pivot: the fist on the tube */, float rollDeg, bool flip, float alongU, float upU, float R[9], float t[3], float tube[3]) {
    float lm[3] = {limb[0], limb[1], limb[2]}, sh[3] = {shoot[0], shoot[1], shoot[2]}; auto un = [](float *v) { const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (l > 1e-6f) for (int k = 0; k < 3; k++) v[k] /= l; };
    un(lm); un(sh);
    auto axisRot = [](const float *a, float deg, float *M) { const float th = deg / 57.2957795f, c = cosf(th), s = sinf(th), k = 1.0f - c;
        M[0] = c + a[0] * a[0] * k; M[1] = a[0] * a[1] * k - a[2] * s; M[2] = a[0] * a[2] * k + a[1] * s; M[3] = a[1] * a[0] * k + a[2] * s; M[4] = c + a[1] * a[1] * k; M[5] = a[1] * a[2] * k - a[0] * s;
        M[6] = a[2] * a[0] * k - a[1] * s; M[7] = a[2] * a[1] * k + a[0] * s; M[8] = c + a[2] * a[2] * k; };
    float Rr[9], Rf[9]; axisRot(sh, rollDeg, Rr); axisRot(lm, flip ? 180.0f : 0.0f, Rf);
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) R[r * 3 + c] = Rf[r * 3] * Rr[c] + Rf[r * 3 + 1] * Rr[3 + c] + Rf[r * 3 + 2] * Rr[6 + c];
    float ulm[3]; for (int r = 0; r < 3; r++) { tube[r] = -(R[r * 3] * sh[0] + R[r * 3 + 1] * sh[1] + R[r * 3 + 2] * sh[2]); ulm[r] = R[r * 3] * lm[0] + R[r * 3 + 1] * lm[1] + R[r * 3 + 2] * lm[2]; }
    for (int q = 0; q < 3; q++) t[q] = grip[q] - (R[q * 3] * grip[0] + R[q * 3 + 1] * grip[1] + R[q * 3 + 2] * grip[2]) + tube[q] * alongU + ulm[q] * upU; }

// The hand around the tube (owner, 0.22.65o: "Jin shouldn't be holding it underhanded with his left hand, he should be gripping over handed"): the game's
// blowgun hold puts the left hand under the tube; the hand is turned deg (180) about the tube's line through the fist, so the same grip closes over it
static inline void handTurn(const float *shoot, const float *pivot, float deg, float R[9], float t[3]) {
    float a[3] = {shoot[0], shoot[1], shoot[2]}; const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); if (l > 1e-6f) for (int k = 0; k < 3; k++) a[k] /= l;
    const float th = deg / 57.2957795f, c = cosf(th), s = sinf(th), k = 1.0f - c;
    R[0] = c + a[0] * a[0] * k; R[1] = a[0] * a[1] * k - a[2] * s; R[2] = a[0] * a[2] * k + a[1] * s; R[3] = a[1] * a[0] * k + a[2] * s; R[4] = c + a[1] * a[1] * k; R[5] = a[1] * a[2] * k - a[0] * s;
    R[6] = a[2] * a[0] * k - a[1] * s; R[7] = a[2] * a[1] * k + a[0] * s; R[8] = c + a[2] * a[2] * k;
    for (int q = 0; q < 3; q++) t[q] = pivot[q] - (R[q * 3] * pivot[0] + R[q * 3 + 1] * pivot[1] + R[q * 3 + 2] * pivot[2]); }

// 0.22.65 (owner, a photo of his left hand closed in a ring round an imagined tube: index over the top, thumb under it, "the blowgun is to the RIGHT of
// his left arm"): the hand is turned round the tube so its wrist side faces the IK forearm - the degrees about the tube that carry the wrist's side
// (wrist - pivot, square to the tube) onto the elbow's side (elbow - pivot, square to the tube). All in the weapon's frame. 0 if either is on the line
static inline float wristToArmDeg(const float *shoot, const float *pivot, const float *wrist, const float *elbow) {
    float a[3] = {shoot[0], shoot[1], shoot[2]}; const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); if (!(l > 1e-6f)) return 0.0f; for (int k = 0; k < 3; k++) a[k] /= l;
    float v[3], w[3]; for (int k = 0; k < 3; k++) { v[k] = wrist[k] - pivot[k]; w[k] = elbow[k] - pivot[k]; }
    const float dv = v[0] * a[0] + v[1] * a[1] + v[2] * a[2], dw = w[0] * a[0] + w[1] * a[1] + w[2] * a[2]; for (int k = 0; k < 3; k++) { v[k] -= a[k] * dv; w[k] -= a[k] * dw; }
    const float lv = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]), lw = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]); if (!(lv > 1e-6f) || !(lw > 1e-6f)) return 0.0f;
    const float c = (v[0] * w[0] + v[1] * w[1] + v[2] * w[2]) / (lv * lw); const float x[3] = {v[1] * w[2] - v[2] * w[1], v[2] * w[0] - v[0] * w[2], v[0] * w[1] - v[1] * w[0]};
    const float sn = (x[0] * a[0] + x[1] * a[1] + x[2] * a[2]) / (lv * lw); return 57.2957795f * atan2f(sn, c); }

static inline bool selfTestHand() {   // the tube along x through (2 3 4): a point on it stays, the knuckles above it (+y) go below (-y), the far side
    bool ok = true; const float sh[3] = {1, 0, 0}, pv[3] = {2, 3, 4}; float R[9], t[3];
    auto app = [&](float x, float y, float z, float *o) { const float p[3] = {x, y, z}; for (int r = 0; r < 3; r++) o[r] = R[r * 3] * p[0] + R[r * 3 + 1] * p[1] + R[r * 3 + 2] * p[2] + t[r]; };
    auto near3 = [](const float *a, float x, float y, float z) { return fabsf(a[0] - x) < 1e-4f && fabsf(a[1] - y) < 1e-4f && fabsf(a[2] - z) < 1e-4f; };
    float o[3]; handTurn(sh, pv, 180.0f, R, t); app(9, 3, 4, o); ok &= near3(o, 9, 3, 4); app(2, 5, 4, o); ok &= near3(o, 2, 1, 4); app(2, 3, 6, o); ok &= near3(o, 2, 3, 2);
    handTurn(sh, pv, 0.0f, R, t); app(2, 5, 4, o); ok &= near3(o, 2, 5, 4);
    {   // the wrist under the tube, the elbow out to +z: -90 deg, and that turn puts the wrist on the elbow's side (along the tube is ignored)
        const float wr[3] = {5, 1, 4}, el[3] = {-20, 3, 30}; const float d = wristToArmDeg(sh, pv, wr, el); ok &= fabsf(d + 90.0f) < 1e-3f;
        handTurn(sh, pv, d, R, t); app(5, 1, 4, o); ok &= fabsf(o[1] - 3.0f) < 1e-4f && o[2] > 4.0f + 1.9f;
        const float wr2[3] = {2, 3, 2}, el2[3] = {0, 3, 9}; ok &= fabsf(fabsf(wristToArmDeg(sh, pv, wr2, el2)) - 180.0f) < 1e-3f;   // opposite sides: half a turn
        const float wr3[3] = {7, 3, 4}; ok &= wristToArmDeg(sh, pv, wr3, el) == 0.0f;   // the wrist on the tube's line: no turn
        ok &= fabsf(wristToArmDeg(sh, pv, el, el)) < 1e-3f; }   // already on the arm's side: none
    return ok; }

static inline bool selfTestGrip() {   // limb 0 1 0, shooting 1 0 0 (the owner's bow_axes_639): the tube's white end is -1 0 0
    bool ok = true; const float lm[3] = {0, 1, 0}, sh[3] = {1, 0, 0}, gp[3] = {2, 3, 4}; float R[9], t[3], tb[3];
    auto near3 = [](const float *a, float x, float y, float z) { return fabsf(a[0] - x) < 1e-4f && fabsf(a[1] - y) < 1e-4f && fabsf(a[2] - z) < 1e-4f; };
    auto app = [&](const float *p, float *o) { for (int r = 0; r < 3; r++) o[r] = R[r * 3] * p[0] + R[r * 3 + 1] * p[1] + R[r * 3 + 2] * p[2] + t[r]; };
    auto rlm = [&](float *o) { for (int r = 0; r < 3; r++) o[r] = R[r * 3] * lm[0] + R[r * 3 + 1] * lm[1] + R[r * 3 + 2] * lm[2]; };
    float g2[3], l2[3];
    gripTurn(lm, sh, gp, 0, false, 0, 0, R, t, tb); app(gp, g2); ok &= near3(tb, -1, 0, 0) && near3(g2, 2, 3, 4) && near3(t, 0, 0, 0);           // nothing: identity, the white end on the -shooting axis
    gripTurn(lm, sh, gp, 90, false, 0, 0, R, t, tb); app(gp, g2); rlm(l2); ok &= near3(tb, -1, 0, 0) && near3(g2, 2, 3, 4) && near3(l2, 0, 0, 1); // roll: the tube and the grip stay, the rest turns about it
    gripTurn(lm, sh, gp, 0, true, 0, 0, R, t, tb); app(gp, g2); rlm(l2); ok &= near3(tb, 1, 0, 0) && near3(g2, 2, 3, 4) && near3(l2, 0, 1, 0);   // flip: end for end (about the limb) - the white end where the bow shoots
    gripTurn(lm, sh, gp, 90, true, 0, 0, R, t, tb); rlm(l2); ok &= near3(tb, 1, 0, 0) && near3(l2, 0, 0, -1);                                  // roll then flip: the roll is about the tube in the weapon's own frame
    gripTurn(lm, sh, gp, 0, false, 5, 0, R, t, tb); app(gp, g2); ok &= near3(g2, -3, 3, 4);                                                       // along: along the tube
    gripTurn(lm, sh, gp, 0, true, 5, 0, R, t, tb); app(gp, g2); ok &= near3(g2, 7, 3, 4);                                                        // ... as turned
    gripTurn(lm, sh, gp, 0, false, 0, 2, R, t, tb); app(gp, g2); ok &= near3(g2, 2, 5, 4);                                                       // up: across it (the limb)
    return ok; }

// 0.22.67 which ranged weapon is in hand. The owner's headset run of 0.22.66: X with the bow up (the game's L2 + D-pad down) gave the game
// the blowgun, but Jin+0x2618 kept reading 0 (bow) - it is the ranged weapon last AIMED, not the selection - and the mod synced to it every
// tick, so the blowgun was posed as a bow (backward, the wrist off the arm). Now: the game's D-pad down while aiming always selects the
// blowgun, so X sets it; the bow switch (Y) clears it; the game's reading is followed only when it CHANGES between two known values.
// 0.22.107 (owner: "the grip is wrong until I hit X twice ... Y twice"; his 15:14 log: X -> "the BLOWGUN now", 110 ms later "the game's ranged weapon reading
// changed to the bow - the mod follows"; Y -> the long bow, 31 ms later "changed to the blowgun - the mod follows"): the reading (Jin+0x2618, the last
// AIMED weapon) lags the game's switch by 0.4-1.3 s, so the echo of the mod's previous switch arrived right after its next one and was followed - the
// flag (and with it the grip, 0.22.104) flipped back to the other weapon. Now every switch the mod sends opens a quiet window (quietMs): readings in it
// are taken as the new baseline, never followed; after it only a real change by the game is
// 0.22.109 (owner after 0.22.107: "nocking an arrow caused the grip to break again", "your grip fix in general is garbage"; his 19:03 log: the bow taken ->
// 16 ms after the mod set the game back to the half bow "changed to the blowgun - the mod follows"; an arrow on the string, 7.7 s after his last Y,
// "changed to the blowgun - the mod follows" mid-draw): the reading changes on its own while the bow is up and drawn - it is not the selection. It is
// no longer followed at all: the mod's own switches decide (X = the blowgun, Y = a bow, and bow_select_on_load sends the mod's choice to the game
// at every load, so the two agree). gameRead only reports that the reading differs (logged)
struct Sel {
    int on = 0, lastRead = -1; uint64_t quietUntil = 0;
    void xPress(uint64_t now = 0, uint64_t quietMs = 2500) { on = 1; quietUntil = now + quietMs; }
    void bowSwitch(uint64_t now = 0, uint64_t quietMs = 2500) { on = 0; quietUntil = now + quietMs; }
    // true = the reading changed to a value other than the mod's choice (for the log); `on` never changes here
    bool gameRead(int v, uint64_t now = 0) { if (v < 0) return false; const bool edge = lastRead >= 0 && v != lastRead; lastRead = v; return edge && v != on && now >= quietUntil; } };
// 0.22.71 (owner: "is it possible to set the equipped weapon to bow every single save load? To ensure less desync between bow and bowgun"): a save load
// makes a new hero; once it has been in gameplay for `delayMs` without a break, the game's own switch to the mod's current bow (L2 held + that bow's
// D-pad) is sent ONCE for that hero - the game, the mod's blowgun flag and its half / long bow all agree from there. bow_select_on_load (1 = on)
struct LoadBow { const void *hero = nullptr; uint64_t since = 0; bool done = false;
    bool step(const void *h, bool play, uint64_t now, uint64_t delayMs) {
        if (!h) return false; if (h != hero) { hero = h; since = 0; done = false; }
        if (done) return false; if (!play) { since = 0; return false; } if (!since) since = now;
        if (now - since >= delayMs) { done = true; return true; } return false; } };
static inline bool selfTestLoadBow() {
    bool ok = true; int a = 1, b = 2;
    { LoadBow l; ok &= !l.step(nullptr, true, 0, 3000); ok &= !l.step(&a, true, 1000, 3000) && !l.step(&a, true, 3900, 3000) && l.step(&a, true, 4000, 3000); ok &= !l.step(&a, true, 9000, 3000); }   // once per hero, after 3 s
    { LoadBow l; l.step(&a, true, 1000, 3000); l.step(&a, false, 2500, 3000); ok &= !l.step(&a, true, 3000, 3000) && !l.step(&a, true, 5900, 3000) && l.step(&a, true, 6000, 3000); }   // a menu / loading break starts the wait again
    { LoadBow l; l.step(&a, true, 0, 3000); l.step(&a, true, 3000, 3000); ok &= !l.step(&b, true, 4000, 3000) && l.step(&b, true, 7000, 3000); }   // the next load (a new hero): again
    return ok; }
static inline bool selfTestSel() {
    bool ok = true;
    { Sel s; ok &= !s.gameRead(0) && s.on == 0; s.xPress(); ok &= s.on == 1; for (int k = 0; k < 20; k++) ok &= !s.gameRead(0); ok &= s.on == 1; }   // a stale 0 never takes the blowgun away
    { Sel s; s.gameRead(0); ok &= s.gameRead(1, 9000) && s.on == 0; ok &= !s.gameRead(0, 9100) && s.on == 0; }                  // 0.22.109 the game's reading is reported, never followed
    { Sel s; ok &= !s.gameRead(1) && s.on == 0; }                                                                                // ... not the first reading either
    { Sel s; s.gameRead(0, 1000); s.bowSwitch(1000); for (int t = 1100; t < 20000; t += 500) s.gameRead((t / 500) & 1, (uint64_t)t); ok &= s.on == 0; }   // the owner's 19:03 log: the reading flips mid-draw - the bow stays
    { Sel s; s.gameRead(1, 500); s.xPress(1000); s.gameRead(0, 5000); ok &= s.on == 1; }                                         // ... and the blowgun stays
    { Sel s; s.gameRead(0); s.xPress(); s.bowSwitch(); ok &= s.on == 0; s.xPress(); s.xPress(); ok &= s.on == 1; }              // Y back to a bow; X again stays on the blowgun
    return ok; }

static inline bool selfTest() {
    bool ok = selfTestGrip() && selfTestHand() && selfTestSel() && selfTestLoadBow(); Cfg c; Out o;
    auto mk = [](float distCm, float deg, float trig, u64 t) { In in; in.mouth[0] = 0; in.mouth[1] = 0; in.mouth[2] = 0; in.mouthpiece[0] = distCm * 0.01f;
        const float a = deg / 57.2957795f; in.tubeAxis[0] = sinf(a); in.tubeAxis[1] = 0; in.tubeAxis[2] = -cosf(a); in.rTrig = trig; in.held = true; in.allowed = true; in.dt = 0.02f; in.t = t; return in; };
    {   // at the mouth: on at 8 cm / 30 deg; off at 12 cm; off at 40+ deg; not on at 10 cm from away
        Sys s; s.step(mk(8, 30, 0, 0), c, o); ok &= o.aimHold && s.atMouth; s.step(mk(11, 30, 0, 20), c, o); ok &= o.aimHold; s.step(mk(12.5f, 30, 0, 40), c, o); ok &= !o.aimHold;
        s.step(mk(10, 0, 0, 60), c, o); ok &= !o.aimHold; s.step(mk(5, 0, 0, 80), c, o); ok &= o.aimHold; s.step(mk(5, 41, 0, 100), c, o); ok &= !o.aimHold;
        s.step(mk(5, 38, 0, 120), c, o); ok &= !o.aimHold; }   // 38 deg from away: not on (35 to come on, 40 to go off)
    {   // a breath fills at the speed, slowed toward full (resist)
        Sys s; u64 t = 0; s.step(mk(5, 0, 0, t), c, o); s.step(mk(5, 0, 1, t += 20), c, o); float b100 = 0, b300 = 0; for (int k = 0; k < 15; k++) { s.step(mk(5, 0, 1, t += 20), c, o); if (k == 4) b100 = s.breath; } b300 = s.breath;
        ok &= o.rtHold && b100 > 0.25f && b100 < 0.33f && b300 < 0.8f && b300 > 2.0f * b100 * 0.8f && b300 < 3.0f * b100; }
    {   // a release under the minimum: no shot, the aim taken again
        Sys s; u64 t = 0; s.step(mk(5, 0, 0, t), c, o); s.step(mk(5, 0, 1, t += 20), c, o); for (int k = 0; k < 5; k++) s.step(mk(5, 0, 1, t += 20), c, o); s.step(mk(5, 0, 0, t += 20), c, o); ok &= !o.fire && o.aimRestart; }
    {   // a full breath + release: one shot, then the reload
        Sys s; u64 t = 0; s.step(mk(5, 0, 0, t), c, o); s.step(mk(5, 0, 1, t += 20), c, o); for (int k = 0; k < 30; k++) s.step(mk(5, 0, 1, t += 20), c, o); s.step(mk(5, 0, 0, t += 20), c, o); ok &= o.fire;
        for (int k = 0; k < 31; k++) s.step(mk(5, 0, 0, t += 20), c, o);   // the reload (620 ms > 600)
        int shots = 0; s.step(mk(5, 0, 1, t += 20), c, o); for (int k = 0; k < 30; k++) { s.step(mk(5, 0, 1, t += 20), c, o); } s.step(mk(5, 0, 0, t += 20), c, o); shots += o.fire; ok &= shots == 1;   // a second one
        Sys s2; t = 0; s2.step(mk(5, 0, 0, t), c, o); s2.step(mk(5, 0, 1, t += 20), c, o); for (int k = 0; k < 30; k++) s2.step(mk(5, 0, 1, t += 20), c, o); s2.step(mk(5, 0, 0, t += 20), c, o);
        s2.step(mk(5, 0, 1, t += 20), c, o); ok &= !o.rtHold; }   // pulled again at once: still reloading, no breath
    {   // the minimum hold: a fast breath that is full in 200 ms still waits for the game's 400 ms
        Sys s; Cfg c2 = c; c2.breathSpeed = 20.0f; u64 t = 0; s.step(mk(5, 0, 0, t), c2, o); s.step(mk(5, 0, 1, t += 20), c2, o); for (int k = 0; k < 9; k++) s.step(mk(5, 0, 1, t += 20), c2, o); s.step(mk(5, 0, 0, t += 20), c2, o); ok &= !o.fire; }
    {   // a slow breath: held past the game's minimum but under breathMin - no shot
        Sys s; Cfg c3 = c; c3.breathSpeed = 1.0f; u64 t = 0; s.step(mk(5, 0, 0, t), c3, o); s.step(mk(5, 0, 1, t += 20), c3, o); for (int k = 0; k < 25; k++) s.step(mk(5, 0, 1, t += 20), c3, o); s.step(mk(5, 0, 0, t += 20), c3, o); ok &= !o.fire && o.aimRestart; }
    {   // no darts: nothing
        Sys s; In in = mk(5, 0, 0, 0); in.darts = 0; s.step(in, c, o); in.rTrig = 1; in.t = 20; s.step(in, c, o); for (int k = 0; k < 30; k++) { in.t += 20; s.step(in, c, o); } in.rTrig = 0; in.t += 20; s.step(in, c, o); ok &= !o.fire && !o.rtHold && o.pulseR == 0.0f; }
    {   // the trigger pulled away from the mouth never fires, and carried to the mouth held it starts nothing
        Sys s; u64 t = 0; s.step(mk(30, 0, 0, t), c, o); s.step(mk(30, 0, 1, t += 20), c, o); for (int k = 0; k < 30; k++) s.step(mk(30, 0, 1, t += 20), c, o); ok &= !o.rtHold; s.step(mk(5, 0, 1, t += 20), c, o); ok &= !o.rtHold;
        for (int k = 0; k < 30; k++) s.step(mk(5, 0, 1, t += 20), c, o); s.step(mk(5, 0, 0, t += 20), c, o); ok &= !o.fire; }
    {   // the ammo taps: up Y, down A, left X, right B - once per push
        Sys s; In in = mk(5, 0, 0, 0); in.rStick[1] = 1; s.step(in, c, o); ok &= o.tapAmmo[0]; s.step(in, c, o); ok &= !o.tapAmmo[0]; in.rStick[1] = 0; s.step(in, c, o);
        in.rStick[1] = -1; s.step(in, c, o); ok &= o.tapAmmo[1]; in.rStick[1] = 0; s.step(in, c, o); in.rStick[0] = -1; s.step(in, c, o); ok &= o.tapAmmo[2]; in.rStick[0] = 0; s.step(in, c, o); in.rStick[0] = 1; s.step(in, c, o); ok &= o.tapAmmo[3]; }
    {   // not held / not allowed: nothing
        Sys s; In in = mk(5, 0, 1, 0); in.held = false; s.step(in, c, o); ok &= !o.aimHold && !o.rtHold; }
    return ok; }
} // namespace blow
