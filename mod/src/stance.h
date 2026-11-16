// stance.h - GoTVR 0.22.62: the stance "held heavy" specials in VR (Piercing Strike, Flurry, Typhoon Kick, Spinning Strike) - pure, self-tested.
// docs/STANCE_SPECIALS_BRIEF.md §6; the numbers are the flat research of 0.22.62 (R0-R2, docs/research/stance-r0-r2.md):
//  - the stance: SetStance 0x8F9550(component, s), component +0x6BC; 0 Stone, 1 Water, 2 Wind, 3 Moon (RT + A / B / Y / X on the pad), 4 the fifth
//    entry of its table (not seen; the brief's Ghost stance), -1 before the first set
//  - Y (Triangle) pressed in a stance launches that stance's heavy start; let go after ~300-400 ms (never before ~600 ms from the press) it launches
//    the special; let go within 250 ms it is the plain heavy (0x9600081C23BEC5CA); held on, the game fires the special by itself 1.50-1.58 s after
//    the press
//  - a Y tap after the special's launch adds the stance's extension (Stone Puncture, Water Flurry 2 taps, Moon Whirlwind; Wind none): Stone takes it
//    from ~650 ms to ~2100 ms after the launch (+100 / +300 ms taps were lost, +2200 began a new heavy); Water already at +500 ms
// The owner's VR input: hold the LEFT trigger (katana in the right hand only) = Y held, a quick re-press after = a Y tap; the game does the rest.
#pragma once
#include <cstdint>
#include <cmath>

namespace stn {
enum Stance { NONE = -1, STONE = 0, WATER = 1, WIND = 2, MOON = 3, GHOST = 4 };
enum Kind { K_NONE = 0, K_SWITCH, K_HOLD, K_SPECIAL, K_EXT, K_PLAIN };
struct Move { unsigned long long id; int stance; int kind; const char *name; };
// Jin's launches (definition +0x18) on the input path 0xB0D45E < 0x87BC17 < 0xB2114C, flat 0.22.62 (this build of the game)
static const Move kMoves[] = {
    {0x0A7BE7084C910A11ull, STONE, K_SWITCH, "to Stone"},          {0x3F65BBEAF5BABCD3ull, WATER, K_SWITCH, "to Water"},
    {0x098942A18D703A96ull, WIND, K_SWITCH, "to Wind"},            {0x6027817F6E55BFC5ull, MOON, K_SWITCH, "to Moon"},
    {0x32A96DD3F27E8E6Eull, STONE, K_HOLD, "Stone heavy held"},    {0x422588D7327F7AB7ull, WATER, K_HOLD, "Water heavy held"},
    {0x90CFB2FCBF18AF88ull, WIND, K_HOLD, "Wind heavy held"},      {0x32A96DDB49D8C6ADull, MOON, K_HOLD, "Moon heavy held"},
    {0xC558A731906F1FE0ull, STONE, K_SPECIAL, "Piercing Strike"},  {0xC558A73402E287F5ull, WATER, K_SPECIAL, "Water held heavy"},
    {0xC558A7367555F00Aull, WIND, K_SPECIAL, "Typhoon Kick"},      {0xC558A738E7C9581Full, MOON, K_SPECIAL, "Spinning Strike"},
    {0x467E6367E4EE86E0ull, STONE, K_EXT, "Puncture"},             {0x467E636A5761EEF5ull, WATER, K_EXT, "Flurry"},
    {0x3A61A4D9ADA591F5ull, WATER, K_EXT, "Flurry (2nd)"},         {0x467E636F3C48BF1Full, MOON, K_EXT, "Whirlwind"},
    {0x9600081C23BEC5CAull, NONE, K_PLAIN, "plain heavy"}};
static inline const Move *moveOf(unsigned long long id) { for (const Move &m : kMoves) if (m.id == id) return &m; return nullptr; }
static inline const char *stanceName(int s) { return s == STONE ? "Stone" : s == WATER ? "Water" : s == WIND ? "Wind" : s == MOON ? "Moon" : s == GHOST ? "Ghost" : "none"; }

struct Cfg {
    float trigOn = 0.6f, trigOff = 0.4f;
    int minHoldMs = 450;     // Y is kept down at least this long: a short pull still gives the special, never the plain heavy (< 250 ms measured)
    int autoFireMs = 1650;   // Y let go here if the trigger is still held (the game fires by itself at 1.50-1.58 s): the pad never sticks
    int tapWindowMs = 2000;  // a re-press within this after Y is let go = a Y tap (Stone's window closes at ~2.1 s); later = a new hold
    int tapMs = 80, aimMs = 300;
    int holdStartMs = 200;   // 0.22.97 (owner: "make sure a quick Y tap doesn't do anything (unless in succession AFTER having held the Y button) - the player must
                             // hold it for the stance attack"): a new press reaches the game only once held this long; let go sooner = nothing at all.
                             // Taps in the window after a hold (the follow-ups) are not delayed. stance_hold_start_ms; 0 = at once (as before)
};
struct In { float lTrig = 0; bool allowed = false; bool leftOnHilt = false, leftOnBlade = false;   /* 0.22.67 leftOnBlade: the left hand holds the blade (Way of the Flame) */ int stance = NONE; unsigned long long t = 0; bool moveOn = false; };
struct Out { bool yDown = false, yTap = false, aimStart = false, aimPush = false, cancel = false, cancelGuard = false, refuse = false, released = false; float hum = 0; int taps = 0; const char *ev = nullptr; };
struct Sys {
    int st = 0;   // 0 idle, 1 holding (Y down), 2 let go: the tap window, 3 pressed - not sent yet (0.22.97 holdStartMs)
    unsigned long long t0 = 0, tRel = 0; bool was = false, trigUp = false; int taps = 0, stance = NONE;
    void step(const In &in, const Cfg &c, Out &o) {
        o = Out{}; const bool down = in.lTrig > (was ? c.trigOff : c.trigOn); const bool press = down && !was; was = down;
        if (st == 2 && (in.leftOnHilt || in.leftOnBlade || !in.allowed || in.t - tRel > (unsigned long long)c.tapWindowMs)) st = 0;   // the window closed
        if (st == 3) {   // 0.22.97 pressed, not sent: a quick tap sends nothing; held long enough, the hold begins (Y down from now)
            if (!down || in.leftOnHilt || in.leftOnBlade || !in.allowed || in.moveOn) { st = 0; o.ev = !down ? "a quick tap - nothing (hold Y for the stance attack)" : "not started"; return; }
            if (in.t - t0 < (unsigned long long)c.holdStartMs) return;
            st = 1; t0 = in.t; trigUp = false; taps = 0; stance = in.stance; o.yDown = true; o.aimStart = true; o.aimPush = true; o.ev = "hold"; return; }
        if (st == 1) {
            // 0.22.66 (docs/OPEN_ISSUES_0_22_6x.md §1; flat matrix: Y held, at +150 ms RT + another stance's button -> the plain heavy; B -> a dodge; LB -> the held
            // heavy's start STOPPED at once and no attack at all after Y): the cancel is the game's own guard (LB pressed with Y still down), not an early Y release
            // (that is always an attack). Only while the hold is still allowed (the sword drawn); otherwise Y is just let go as before
            if (in.leftOnHilt || in.leftOnBlade || !in.allowed) { st = 0; o.cancel = true; o.cancelGuard = in.allowed; o.ev = in.leftOnHilt ? "cancelled: the left hand took the hilt" : in.leftOnBlade ? "cancelled: the left hand took the blade (Way of the Flame)" : "cancelled: not allowed any more"; return; }
            const unsigned long long held = in.t - t0; if (!down) trigUp = true;
            if ((trigUp && held >= (unsigned long long)c.minHoldMs) || held >= (unsigned long long)c.autoFireMs) {
                st = 2; tRel = in.t; o.released = true; o.ev = held >= (unsigned long long)c.autoFireMs && !trigUp ? "let go (the game's own time)" : "let go"; return; }
            o.yDown = true; o.aimPush = held < (unsigned long long)c.aimMs; o.hum = fminf(1.0f, (float)held / (float)c.autoFireMs); return; }
        if (!press) return;
        // a re-press in the window while the special's move plays: one Y tap (the game decides what it has unlocked). 0.22.65 (review: with no move playing -
        // no special launched, or it ended - the game took the tap as a new plain heavy, an attack animation): then it is a new hold instead
        if (st == 2) { if (in.moveOn) { taps++; o.yTap = true; o.taps = taps; o.ev = "tap"; return; } st = 0; }
        if (!in.allowed || in.stance < STONE || in.leftOnHilt || in.leftOnBlade) { o.refuse = true; o.ev = !in.allowed ? "refused: not now" : in.leftOnHilt ? "refused: both hands on the katana (that is the heavy charge)" : in.leftOnBlade ? "refused: the left hand holds the blade (Way of the Flame)" : "refused: no stance known"; return; }
        if (in.moveOn) { o.yTap = true; o.ev = "a move is playing - a tap only"; return; }   // never a second hold over a move: the game's own buffering
        if (c.holdStartMs > 0) { st = 3; t0 = in.t; return; }   // 0.22.97 not yet: held long enough first
        st = 1; t0 = in.t; trigUp = false; taps = 0; stance = in.stance; o.yDown = true; o.aimStart = true; o.aimPush = true; o.ev = "hold"; }
};

// §5 per move: who owns the arms, whether the view's yaw is held while Jin turns, the neutral vignette over a spin
struct Policy { bool gameArms, holdYaw, vignette; };
static inline Policy policy(int stance, bool armsYours) {
    switch (stance) {
        case STONE: return {!armsYours, true, false};   // a step + thrust: the thrust IS the arm; the view does not turn with the step
        case WATER: return {!armsYours, false, false};  // in place, cuts faster than a hand can follow
        case WIND:  return {false, true, false};        // a kick: the legs; your katana arm stays yours
        case MOON:  return {!armsYours, true, true};    // 1-3 full turns: never the view's yaw; a short neutral vignette over each
        default:    return {false, false, false}; } }

// self-tests (gotvr.cpp stStance)
struct Rig { Sys s; Cfg c; In in; Out o; unsigned long long t = 1000; Rig() { c.holdStartMs = 0; }   /* the tests before 0.22.97: sent at the press */ void at(unsigned long long ms) { t = ms; in.t = t; s.step(in, c, o); } };
// 0.22.97 a quick Y tap sends nothing; a hold reaches the game after holdStartMs and plays as before; the follow-up taps after a hold are not delayed
static inline bool selfTestHoldStart() {
    bool ok = true;
    { Rig r; r.c.holdStartMs = 200; r.in.allowed = true; r.in.stance = STONE; r.at(1000); r.in.lTrig = 0.9f; r.at(1010); ok &= !r.o.yDown && !r.o.aimStart;   // pressed: nothing yet
      r.at(1150); ok &= !r.o.yDown; r.in.lTrig = 0.0f; r.at(1160); ok &= !r.o.yDown && !r.o.released; r.at(1700); ok &= !r.o.yDown && r.s.st == 0; }   // let go at 150 ms: nothing at all
    { Rig r; r.c.holdStartMs = 200; r.in.allowed = true; r.in.stance = STONE; r.at(1000); r.in.lTrig = 0.9f; r.at(1010); r.at(1100); ok &= !r.o.yDown;
      r.at(1215); ok &= r.o.yDown && r.o.aimStart;                    // held past 200 ms: the hold begins
      r.in.lTrig = 0.0f; r.at(1300); ok &= r.o.yDown;                  // let go soon after: Y still down to the minimum ...
      r.at(1665); ok &= r.o.released;                                  // ... 450 ms after the hold began, then the special
      r.in.moveOn = true; r.at(1800); r.in.lTrig = 0.9f; r.at(1810); ok &= r.o.yTap; }   // a tap in the window while the move plays: a follow-up at once
    { Rig r; r.c.holdStartMs = 200; r.in.allowed = true; r.in.stance = STONE; r.at(1000); r.in.lTrig = 0.9f; r.at(1010); r.in.leftOnHilt = true; r.at(1100); ok &= r.s.st == 0 && !r.o.yDown; }   // two hands meanwhile: nothing
    return ok; }
static inline bool selfTestHold() {
    bool ok = true;
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.lTrig = 0; r.at(1000); r.in.lTrig = 0.9f; r.at(1010); ok &= r.o.yDown && r.o.aimStart && r.o.aimPush;   // pulled: Y down, aimed
      r.at(1400); ok &= r.o.yDown && !r.o.aimPush;                    // past the aim time: still down
      r.in.lTrig = 0.0f; r.at(1500); ok &= r.o.released && !r.o.yDown; // let go after the minimum: Y up = the special
      r.at(1600); ok &= !r.o.yDown; }
    { Rig r; r.in.allowed = true; r.in.stance = MOON; r.in.lTrig = 0.9f; r.at(1000); r.in.lTrig = 0.0f; r.at(1100); ok &= r.o.yDown;   // a 100 ms pull: Y kept down ...
      r.at(1449); ok &= r.o.yDown; r.at(1450); ok &= r.o.released; }  // ... to the minimum hold, then the special (never the plain heavy)
    { Rig r; r.in.allowed = true; r.in.stance = WIND; r.in.lTrig = 0.9f; r.at(1000); r.at(2649); ok &= r.o.yDown; r.at(2650); ok &= r.o.released;   // held on: let go at the game's time
      r.at(2700); ok &= !r.o.yDown && !r.o.yTap; }                     // the trigger still held is no tap
    return ok; }
static inline bool selfTestTaps() {
    bool ok = true;
    { Rig r; r.in.allowed = true; r.in.stance = WATER; r.in.lTrig = 0.9f; r.at(1000); r.in.lTrig = 0; r.at(1500); ok &= r.o.released; r.in.moveOn = true;   // the special's move plays
      r.in.lTrig = 0.9f; r.at(1700); ok &= r.o.yTap && r.o.taps == 1; r.in.lTrig = 0; r.at(1750);   // re-press: a tap, not a new hold
      r.in.lTrig = 0.9f; r.at(1900); ok &= r.o.yTap && r.o.taps == 2 && !r.o.yDown; r.in.lTrig = 0; r.at(1950);
      r.in.moveOn = false; r.in.lTrig = 0.9f; r.at(3600); ok &= !r.o.yTap && r.o.yDown && r.o.aimStart; }   // after the window: a new hold
    { Rig r; r.in.allowed = true; r.in.stance = WIND; r.in.lTrig = 0.9f; r.at(1000); r.in.lTrig = 0; r.at(1500); r.in.lTrig = 0.9f; r.at(1700); ok &= !r.o.yTap && r.o.yDown; }   // 0.22.65 in the window but no move playing: a new hold, never a bare tap
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.lTrig = 0.9f; r.at(1000); r.in.lTrig = 0; r.at(1500);
      r.in.leftOnHilt = true; r.at(1600); r.in.leftOnHilt = false; r.in.lTrig = 0.9f; r.at(1700); ok &= !r.o.yTap && r.o.yDown; }   // two hands closed the window
    return ok; }
static inline bool selfTestRefuse() {
    bool ok = true;
    { Rig r; r.in.allowed = true; r.in.stance = NONE; r.in.lTrig = 0.9f; r.at(1000); ok &= r.o.refuse && !r.o.yDown; r.at(1100); ok &= !r.o.refuse && !r.o.yDown; }   // no stance: one refusal tick
    { Rig r; r.in.allowed = false; r.in.stance = STONE; r.in.lTrig = 0.9f; r.at(1000); ok &= r.o.refuse && !r.o.yDown; }       // not allowed (sheathed, riding ...)
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.leftOnHilt = true; r.in.lTrig = 0.9f; r.at(1000); ok &= r.o.refuse && !r.o.yDown; }   // both hands: the heavy charge's
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.lTrig = 0.9f; r.at(1000); r.in.leftOnHilt = true; r.at(1100); ok &= r.o.cancel && r.o.cancelGuard && !r.o.yDown; r.in.leftOnHilt = false; r.at(1200); ok &= !r.o.yDown; }   // the left hand on the hilt cancels
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.lTrig = 0.9f; r.at(1000); r.in.allowed = false; r.at(1100); ok &= r.o.cancel && !r.o.cancelGuard; }   // no longer allowed (sheathed, riding...): no guard press, Y only let go
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.lTrig = 0.9f; r.at(1000); r.in.lTrig = 0; r.at(1100); ok &= r.o.yDown && !r.o.released; r.at(1000 + (unsigned long long)r.c.minHoldMs); ok &= r.o.released && !r.o.cancel; }   // a 100 ms pull: Y kept down to the minimum hold (the special), never let go early (the plain heavy)
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.moveOn = true; r.in.lTrig = 0.9f; r.at(1000); ok &= r.o.yTap && !r.o.yDown; r.at(1500); ok &= !r.o.yDown; }   // a move playing: a tap only
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.lTrig = 0.5f; r.at(1000); ok &= !r.o.yDown && !r.o.refuse; }   // under the on threshold: nothing
    // 0.22.67 (owner: "you shouldn't be able to trigger stance moves when holding the sword blade for divine fire"; his run: a Stone hold began while his left hand gripped the blade)
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.leftOnBlade = true; r.in.lTrig = 0.9f; r.at(1000); ok &= r.o.refuse && !r.o.yDown; r.at(1100); ok &= !r.o.yDown; }   // the blade held: no hold
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.lTrig = 0.9f; r.at(1000); r.in.leftOnBlade = true; r.at(1100); ok &= r.o.cancel && r.o.cancelGuard && !r.o.yDown; }        // taken mid-hold: the guard cancel, no attack
    { Rig r; r.in.allowed = true; r.in.stance = STONE; r.in.lTrig = 0.9f; r.at(1000); r.in.lTrig = 0; r.at(1500); r.in.moveOn = true; r.in.leftOnBlade = true; r.in.lTrig = 0.9f; r.at(1600); ok &= !r.o.yTap; }   // no taps with the blade held
    return ok; }
static inline bool selfTestMoves() {
    bool ok = true; const Move *m = moveOf(0xC558A738E7C9581Full); ok &= m && m->stance == MOON && m->kind == K_SPECIAL;
    m = moveOf(0x467E6367E4EE86E0ull); ok &= m && m->stance == STONE && m->kind == K_EXT; ok &= moveOf(0x2370580330E7BB16ull) == nullptr;   // the put-away is no stance move
    const Policy pm = policy(MOON, false), pw = policy(WIND, false), ps = policy(STONE, true), pa = policy(WATER, false);
    ok &= pm.gameArms && pm.holdYaw && pm.vignette && !pw.gameArms && pw.holdYaw && !pw.vignette && !ps.gameArms && ps.holdYaw && pa.gameArms && !pa.holdYaw;
    ok &= !policy(NONE, false).gameArms; return ok; }
static inline bool selfTest() { return selfTestHold() && selfTestTaps() && selfTestRefuse() && selfTestMoves(); }
} // namespace stn

// 0.22.62 the flute's arms (owner: "flute arm ownership must follow the flute action's launch/stop, not the movement input; fingers yield with
// the arms"; flat 0.22.62: the flute swipe launches 0x74B2D5B8EEAE1E46 on Jin, the game's own stop (B) launches 0x79B86E373BFEC5C8, then idle):
// asked (the wheel / swipe) = the game's arms for 2.5 s while its launch is awaited; launched = the game's until the action stops or the end
// launch comes - moving no longer hands them back; a launch never seen = back after the wait. The fingers take the arms' weight (gotvr.cpp).
namespace flt {
static const unsigned long long START = 0x74B2D5B8EEAE1E46ull, END = 0x79B86E373BFEC5C8ull;
enum Ev { E_ASK, E_LAUNCH, E_END, E_STOP, E_MOVE };
struct St { bool on = false; unsigned long long until = 0; };
static inline unsigned long long step(St &s, Ev e, unsigned long long now) {   // returns until when the game owns the arms for the flute (0 = not the flute's)
    switch (e) {
        case E_ASK: if (!s.on && s.until < now + 2500) s.until = now + 2500; break;
        case E_LAUNCH: s.on = true; s.until = now + 3600000ull; break;
        case E_END: case E_STOP: if (s.on || s.until > now) { s.on = false; s.until = now + 300; } break;
        case E_MOVE: break; }   // walking while playing keeps the flute's arms
    return s.until; }
static inline bool selfTest() {
    bool ok = true; St s;
    ok &= step(s, E_ASK, 1000) == 3500 && !s.on;                       // asked: the arms wait 2.5 s for the launch
    ok &= step(s, E_LAUNCH, 1300) > 1300 + 600000 && s.on;            // launched: the game's until it stops
    ok &= step(s, E_MOVE, 5000) > 600000;                             // moving does not hand them back
    ok &= step(s, E_STOP, 9000) == 9300 && !s.on;                     // its stop: back (eased by the arms' gate)
    St t; step(t, E_ASK, 1000); ok &= t.until == 3500;                // never launched: back after the wait
    St u; step(u, E_LAUNCH, 1000); ok &= step(u, E_END, 4000) == 4300; // the end launch also hands them back
    St v; ok &= step(v, E_END, 1000) == 0;                            // an end with no flute: nothing
    return ok; }
} // namespace flt
