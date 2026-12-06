#include "even_pace.h"
#include <cstdio>
static int fails = 0; static void check(bool ok, const char *what) { if (!ok) { fails++; std::printf("FAIL: %s\n", what); } }
int main() {
    using namespace even_pace;
    { State s; int cap = 90; for (int i = 0; i < 60; i++) cap = step(s, 90.0, 89.5, 9.0, 90); check(cap == 90 && !s.half, "a game that holds the headset's rate is never slowed"); }
    { State s; int cap = step(s, 90.0, 65.0, 15.0, 90); check(cap == 90, "one slow second changes nothing"); cap = step(s, 90.0, 90.0, 9.0, 90); cap = step(s, 90.0, 65.0, 15.0, 90); cap = step(s, 90.0, 65.0, 15.0, 90);
      check(cap == 90, "a hitch between good seconds starts the count again"); cap = step(s, 90.0, 65.0, 15.0, 90); check(cap == 45 && s.half, "three slow seconds in a row: exactly half the headset's rate (captured: 65 pairs a second at 90 Hz)"); }
    { State s; s.half = true; int cap = 45; for (int i = 0; i < 30; i++) cap = step(s, 90.0, 45.0, 15.0, 90); check(cap == 45, "at the half rate, 45 pairs a second is not 'slow' and 15 ms a pair has no headroom: it stays"); 
      for (int i = 0; i < 4; i++) cap = step(s, 90.0, 45.0, 8.0, 90); check(cap == 45, "four seconds of headroom are not enough"); cap = step(s, 90.0, 45.0, 12.0, 90); for (int i = 0; i < 4; i++) cap = step(s, 90.0, 45.0, 8.0, 90);
      check(cap == 45, "a heavy second starts the count again"); cap = step(s, 90.0, 45.0, 8.0, 90); check(cap == 90 && !s.half, "five seconds in a row with the game's own time under 85 % of a headset frame: back to the full rate"); }
    { State s; s.half = true; int cap = 0; for (int i = 0; i < 10; i++) cap = step(s, 90.0, 45.0, 0.0, 90); check(cap == 45, "no measurement of the game's own time never raises the rate"); }
    { State s; int cap = 0; for (int i = 0; i < 5; i++) cap = step(s, 72.0, 50.0, 18.0, 72); check(cap == 36, "72 Hz: half is 36"); for (int i = 0; i < 5; i++) cap = step(s, 120.0, 50.0, 18.0, 120); check(cap == 60, "the half follows the headset's rate (120 Hz: 60)"); }
    { State s; s.half = true; check(step(s, 0.0, 30.0, 10.0, 58) == 58 && !s.half, "no headset rate known: the cap as it was, the state cleared"); }
    { State s; int cap = 0; for (int i = 0; i < 5; i++) cap = step(s, 90.0, 0.0, 0.0, 90); check(cap == 90, "a second with no pairs at all (a load, a pause) is not a slow game"); }
    check(halfStepUs(90.0) == 22222 && halfStepUs(72.0) == 27778 && halfStepUs(89.9) == 22247 && halfStepUs(10.0) == 0, "the half-rate wait is exactly two headset frames");
    std::printf("even pacing: %d failures\n", fails); return fails ? 1 : 0; }
