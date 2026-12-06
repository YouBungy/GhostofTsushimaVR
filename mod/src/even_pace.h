// 29 Nov (owner: "make an even pacing setting (off by default)"; tester Yang, Pimax Crystal Super at 90 Hz, 28 Nov: the headset held 90 of 90 while
// the game made 60 - 70 pairs a second - a third of the frames shown twice, in no pattern: "feels like the FPS locks short sometimes").
// When the game cannot make a new pair for every headset frame, an EVEN rate looks steadier than a higher uneven one: exactly half the headset's
// rate, so every pair is on screen for exactly two frames (the runtime's motion smoothing, if the player turns it on, fills the other one).
// The rule is the one SteamVR's own reprojection and the Cyberpunk VR port's "half-rate pacing" use: go to half only after the rate has been missed
// for several seconds in a row (one hitch changes nothing), come back only once the game's own time per pair has had headroom for longer.
// No game memory here: even_pace_test.
#pragma once
namespace even_pace {
struct State { bool half = false; int slow = 0, fast = 0; };
constexpr int kSlowSeconds = 3, kFastSeconds = 5;
// Once a second. displayHz: the headset's rate; pairsPerSec: pairs the game made in that second (at the full cap); ownMs: the game's own time per
// pair without any pacing wait (0 = not known); capMax: the full cap (the headset's rate). Returns the cap to use: capMax, or half the display rate.
inline int step(State &s, double displayHz, double pairsPerSec, double ownMs, int capMax) {
    if (!(displayHz >= 50.0) || capMax <= 0) { s = State{}; return capMax; }
    const double period = 1000.0 / displayHz; int half = (int)(displayHz * 0.5 + 0.5); if (half > capMax) half = capMax;
    if (!s.half) { s.fast = 0;
        if (pairsPerSec > 1.0 && pairsPerSec < 0.95 * displayHz) { if (++s.slow >= kSlowSeconds) { s.half = true; s.slow = 0; } } else s.slow = 0; }
    else { s.slow = 0;
        if (ownMs > 0.0 && ownMs <= 0.85 * period) { if (++s.fast >= kFastSeconds) { s.half = false; s.fast = 0; } } else s.fast = 0; }
    return s.half ? half : capMax; }
// The wait between two pairs at the half rate: exactly two headset frames (microseconds), from the runtime's own refresh rate - an integer "45 a
// second" drifts against an 89.9 Hz headset.
inline long long halfStepUs(double displayHz) { return displayHz >= 50.0 ? (long long)(2.0e6 / displayHz + 0.5) : 0; }
}
