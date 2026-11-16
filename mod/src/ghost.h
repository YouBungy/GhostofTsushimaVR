// ghost.h - GoTVR 0.22.64: Ghost Stance in VR (first person) - pure, self-tested.
// docs/GHOST_STANCE_BRIEF.md §4 / §6 (the owner: first person, not the brief's third person), from the static research of 0.22.64
// (docs/research/ghost-stance-r1-r2.md):
//  - the game calls it "Brutal Stance"; its component (0x8F1790(hero) -> +0x4D70 of the hero's 0x21E part) holds the state at +0x50
//    (-1 none, 1 the leader-kill lead-in, 2 IN the stance), the action count at +0x90 and the limit is the hero's stat 0x10B
//  - the state's only setter is 0xB5E670(component, state); leaving 2 clears the count
//  - the count's writer is 0xB5D2D0(component, victim): count + 1, then the other tracked enemies react (fear); the game's own kill handler
//    0xB5DD90 calls it when Jin kills while the state is 2 and the blow carries the finisher's tags - a VR blow may not, so the core asks for
//    the writer itself if the game has not counted within countWaitMs
//  - the script exits the stance by itself once the count reaches the limit (HAS_REACHED_BRUTAL_STANCE_ACTION_LIMIT = 0xB5C370)
// The owner's spec: activated as on flat (both stick clicks = L3 + R3, the game decides if the meter is full); no finisher animations - every
// katana blow kills in one hit, unblockable; and (owner, 17:17) "the player can't drop the sword or grab anything else until it runs out".
#pragma once
#include <cstdint>

namespace gho {
typedef unsigned long long u64;
enum { ST_NONE = -1, ST_LEADER = 1, ST_ON = 2 };

// both stick clicks within chordMs of each other = L3 + R3 held holdMs (0.19.29's rule, moved here to be tested); again only 400 ms after
struct Chord {
    u64 lAt = 0, rAt = 0, until = 0; bool lW = false, rW = false;
    // returns true while L3 + R3 are to be held; fired = this call started a chord
    bool step(bool l, bool r, u64 now, int chordMs, int holdMs, bool *fired = nullptr) {
        if (fired) *fired = false;
        if (l && !lW) lAt = now; if (r && !rW) rAt = now; lW = l; rW = r;
        if (l && r && lAt && rAt && (lAt > rAt ? lAt - rAt : rAt - lAt) < (u64)chordMs && (until == 0 || now >= until + 400)) { until = now + (u64)holdMs; lAt = rAt = 0; if (fired) *fired = true; }   /* 0.22.65 review: both clicks held down do not fire again - a new press of each is needed */
        return until && now < until; }
};

struct Cfg { int countWaitMs = 250; };
struct In { int state = ST_NONE; int count = 0; u64 t = 0; u64 killed = 0; /* a lethal VR blow killed this enemy (its pointer) this step, 0 = none */ int killedC0 = -1; /* 0.22.65 the count read just BEFORE that blow (-1 unknown) */ };
struct Out { bool on = false, enter = false, exit = false, lethal = false, lock = false; u64 countFor = 0; /* call the count writer for this victim */ const char *ev = ""; };
struct Sys {
    bool on = false; struct P { u64 v, at; int c0; } pend[4] = {}; int nPend = 0;
    void step(const In &in, const Cfg &c, Out &o) {
        o = Out{}; const bool now = in.state == ST_ON;
        if (now && !on) { o.enter = true; o.ev = "entered"; nPend = 0; }
        if (!now && on) { o.exit = true; o.ev = "exited"; nPend = 0; }
        on = now; o.on = on; o.lethal = on; o.lock = on;
        if (!on) return;
        if (in.killed) {   // once per enemy; each pending kill expects one more count than the ones before it
            bool dup = false; for (int k = 0; k < nPend; k++) dup |= pend[k].v == in.killed;
            // 0.22.65 (review: the game counts a kill INSIDE the blow, before this step reads the count - count + nPend then expected one more than the
            // game would ever give, and the kill was counted twice): the expectation is the count from just before the blow, and one past the kill pending before it
            if (!dup && nPend < 4) { int c0 = in.killedC0 >= 0 ? in.killedC0 : in.count + nPend; if (in.killedC0 >= 0 && nPend > 0 && c0 < pend[nPend - 1].c0 + 1) c0 = pend[nPend - 1].c0 + 1;
                pend[nPend] = {in.killed, in.t, c0}; nPend++; } }
        for (int k = 0; k < nPend; k++) {
            if (in.count > pend[k].c0) { for (int j = k; j + 1 < nPend; j++) pend[j] = pend[j + 1]; nPend--; k--; continue; }   // the game counted it
            if (in.t - pend[k].at >= (u64)c.countWaitMs && !o.countFor) { o.countFor = pend[k].v; o.ev = "the game did not count a kill - counted";
                for (int j = k; j + 1 < nPend; j++) pend[j] = pend[j + 1]; nPend--; k--; } }
    }
};

// the UI guard: while the stance is on, 4 s after it ended, and while the meter is full, the HUD image's dark edges and a letterboxed camera are not a
// cutscene (u0264 simulator: the activation's letterboxed close-up, then the full meter's edge glow, held first person off for over a minute)
static inline bool uiGuard(bool on, u64 offAt, bool meterFull, u64 now) { return on || meterFull || (offAt && now - offAt < 4000); }
// the HUD image's dark edges that began under the guard stay "not a cutscene" until the HUD image is clean for cleanReads reads in a row (u0264 sim: the
// stance's edge glow outlived the stance and the meter by over a minute); a cutscene's bars that start with the HUD clean count as before
struct GlowLatch { bool on = false; int clean = 0;
    bool ignore(bool guard, bool hit, int cleanReads = 30) { if (guard && hit) on = true; if (!on) return false;
        if (hit) { clean = 0; return true; } if (++clean >= cleanReads) { on = false; clean = 0; } return false; } };
static inline bool selfTestGlow() {
    bool ok = true; GlowLatch g;
    ok &= !g.ignore(false, true);                       // no guard: a hit counts
    ok &= g.ignore(true, true);                         // under the guard: ignored
    for (int i = 0; i < 100; i++) ok &= g.ignore(false, true);   // the glow outlives the guard: still ignored
    for (int i = 0; i < 29; i++) ok &= !g.ignore(false, false); ok &= g.ignore(false, true);   // 29 clean reads are not enough
    for (int i = 0; i < 30; i++) g.ignore(false, false); ok &= !g.ignore(false, true);          // 30 clean reads: a later hit counts again
    return ok; }
static inline bool selfTestChord() {
    bool ok = true; Chord ch; bool f = false;
    // two clicks 100 ms apart -> one chord, held 150 ms
    ok &= !ch.step(true, false, 1000, 250, 150, &f) && !f; ok &= ch.step(true, true, 1100, 250, 150, &f) && f; ok &= ch.step(true, true, 1200, 250, 150, &f) && !f;
    ok &= !ch.step(false, false, 1260, 250, 150, &f);
    // 400 ms apart -> no chord
    Chord c2; ok &= !c2.step(true, false, 5000, 250, 150, &f); ok &= !c2.step(true, true, 5400, 250, 150, &f) && !f;   // left held, right 400 ms later
    ok &= !c2.step(false, true, 5420, 250, 150, &f); ok &= c2.step(true, true, 5450, 250, 150, &f) && f;   // a fresh left press 50 ms after the right one is a chord
    // not again within 400 ms of the end of the last one
    Chord c3; c3.step(true, true, 100, 250, 150, &f); ok &= f; c3.step(false, false, 300, 250, 150); c3.step(true, true, 500, 250, 150, &f); ok &= !f; c3.step(false, false, 600, 250, 150);
    c3.step(true, true, 700, 250, 150, &f); ok &= f;
    {   // 0.22.65 both sticks held down for 2 s after a chord: it fires once
        Chord ch; int n = 0; bool f = false; for (u64 t = 0; t <= 2000; t += 10) { ch.step(true, true, 1000 + t, 250, 200, &f); n += f; } ok &= n == 1; }
    return ok; }
static inline bool selfTestState() {
    bool ok = true; Sys s; Cfg c; Out o; In in;
    in.state = ST_NONE; in.t = 10; s.step(in, c, o); ok &= !o.on && !o.lethal && !o.lock && !o.enter;
    in.state = ST_LEADER; in.t = 20; s.step(in, c, o); ok &= !o.on && !o.lethal;   // the leader-kill lead-in is not the stance
    in.state = ST_ON; in.t = 30; s.step(in, c, o); ok &= o.on && o.enter && o.lethal && o.lock && !o.exit;
    in.t = 40; s.step(in, c, o); ok &= o.on && !o.enter;
    in.state = ST_NONE; in.t = 50; s.step(in, c, o); ok &= !o.on && o.exit && !o.lethal && !o.lock;
    ok &= uiGuard(true, 0, false, 100) && uiGuard(false, 0, true, 100) && uiGuard(false, 1000, false, 4999) && !uiGuard(false, 1000, false, 5000) && !uiGuard(false, 0, false, 100);
    return ok; }
static inline bool selfTestCount() {
    bool ok = true; Cfg c; Out o; In in;
    {   // the game counts the kill by itself: nothing asked
        Sys s; in = In{}; in.state = ST_ON; in.t = 0; s.step(in, c, o); in.killed = 0xA; in.t = 10; s.step(in, c, o); ok &= !o.countFor; in.killed = 0;
        in.count = 1; in.t = 100; s.step(in, c, o); ok &= !o.countFor; in.t = 1000; s.step(in, c, o); ok &= !o.countFor; }
    {   // it does not: asked once, after countWaitMs, for that victim; never twice
        Sys s; in = In{}; in.state = ST_ON; s.step(in, c, o); in.killed = 0xB; in.t = 10; s.step(in, c, o); in.killed = 0;
        in.t = 200; s.step(in, c, o); ok &= !o.countFor; in.t = 260; s.step(in, c, o); ok &= o.countFor == 0xB; in.t = 600; s.step(in, c, o); ok &= !o.countFor; }
    {   // 0.22.65 the game counts INSIDE the blow (the count is already 1 when the kill is seen; before the blow it was 0): nothing asked
        Sys s; in = In{}; in.state = ST_ON; s.step(in, c, o); in.killed = 0xF; in.killedC0 = 0; in.count = 1; in.t = 10; s.step(in, c, o); in.killed = 0; in.killedC0 = -1;
        int n = 0; for (u64 t = 20; t < 1000; t += 10) { in.t = t; s.step(in, c, o); n += o.countFor != 0; } ok &= n == 0; }
    {   // two kills in one cut, neither counted by the game (count 0 before both): both asked for, one at a time
        Sys s; in = In{}; in.state = ST_ON; s.step(in, c, o); in.killed = 0x11; in.killedC0 = 0; in.t = 10; s.step(in, c, o); in.killed = 0x12; in.killedC0 = 0; in.t = 11; s.step(in, c, o); in.killed = 0; in.killedC0 = -1;
        int n = 0; for (u64 t = 20; t < 1000; t += 10) { in.t = t; s.step(in, c, o); if (o.countFor) { n++; in.count++; } } ok &= n == 2; }
    {   // the same enemy twice (two touches of one cut): one count
        Sys s; in = In{}; in.state = ST_ON; s.step(in, c, o); in.killed = 0xC; in.t = 10; s.step(in, c, o); in.t = 20; s.step(in, c, o); in.killed = 0;
        int n = 0; for (u64 t = 30; t < 1000; t += 10) { in.t = t; s.step(in, c, o); n += o.countFor != 0; } ok &= n == 1; }
    {   // two enemies in one cut, the game counts one: the other is asked for
        Sys s; in = In{}; in.state = ST_ON; s.step(in, c, o); in.killed = 0xD; in.t = 10; s.step(in, c, o); in.killed = 0xE; in.t = 11; s.step(in, c, o); in.killed = 0;
        in.count = 1; in.t = 50; s.step(in, c, o); ok &= !o.countFor; u64 got = 0; for (u64 t = 60; t < 1000; t += 10) { in.t = t; s.step(in, c, o); if (o.countFor) got = o.countFor; } ok &= got == 0xE; }
    {   // the stance ends before the wait is over: nothing asked
        Sys s; in = In{}; in.state = ST_ON; s.step(in, c, o); in.killed = 0xF; in.t = 10; s.step(in, c, o); in.killed = 0; in.state = ST_NONE; in.t = 100; s.step(in, c, o);
        in.t = 1000; s.step(in, c, o); ok &= !o.countFor; }
    {   // a kill while not in the stance: nothing asked
        Sys s; in = In{}; in.state = ST_NONE; in.killed = 0x10; in.t = 10; s.step(in, c, o); in.killed = 0; in.t = 1000; s.step(in, c, o); ok &= !o.countFor; }
    return ok; }
} // namespace gho
