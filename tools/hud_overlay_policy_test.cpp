// The window in which the host keys the game's own damage / low-health / heal overlay out of the HUD image (hud_overlay_policy.h).
#include "../mod/src/hud_overlay_policy.h"
#include <cstdio>
static int fails = 0;
static void chk(bool v, const char *w) { if (!v) { std::printf("FAIL: %s\n", w); fails++; } }
int main() {
    using namespace hud_overlay;
    { State s; chk(step(s, true, 100, 100, 1000) == 0 && !active(s, 1000), "the first sample: no hit, no heal, nothing keyed");
      chk(step(s, true, 80, 100, 2000) == Hit && active(s, 2000) && active(s, 3499) && !active(s, 3500), "a hit: keyed for 1.5 s (as before)");
      chk(step(s, true, 80.3f, 100, 5000) == 0 && !active(s, 5000), "a change under half a point: nothing"); }
    { State s; step(s, true, 60, 100, 1000); chk(step(s, true, 85, 100, 2000) == Heal && active(s, 2000) && active(s, 4499) && !active(s, 4500), "a heal: keyed for 2.5 s (was never keyed)"); }
    {   // the owner's duel: 1.0 health of 100 for many seconds, no new hit - the low-health darkening stays up
        State s; step(s, true, 30, 100, 1000); chk(step(s, true, 1, 100, 2000) == (Hit | Low), "the blow that leaves 1 health: a hit and low");
        bool all = true; for (uint64_t t = 2100; t <= 32000; t += 100) { step(s, true, 1, 100, t); all &= active(s, t); }
        chk(all, "30 s at 1 health without a new hit: keyed throughout (was 1.5 s)");
        chk(step(s, true, 75, 100, 32100) == Heal && active(s, 34000) && active(s, 34599), "healed out of it: the heal window and the low tail cover the fade-out");
        step(s, true, 75, 100, 36000); chk(!active(s, 36000), "healthy again, 3.9 s later: the plain copy path again"); }
    { State s; step(s, true, 44, 100, 1000); chk(active(s, 1000), "44 % is low"); State q; step(q, true, 46, 100, 1000); chk(!active(q, 1000), "46 % is not"); }
    {   // no vitals (a load / the title): the first good sample after it is not a hit or a heal
        State s; step(s, true, 20, 100, 1000); chk(step(s, false, 0, 0, 2000) == 0, "no vitals: nothing");
        chk(step(s, true, 100, 100, 9000) == 0 && !active(s, 9000), "the first sample after a load at full health: no heal window, the low tail long over"); }
    { State s; chk(!active(s, 0) && !active(s, 123456), "never hit: never keyed"); State q; q.hitAt = 5000; chk(!active(q, 4000), "a stamp from the future (clock order) does not key"); }
    std::printf("hud_overlay_policy_test: %s\n", fails ? "FAIL" : "PASS"); return fails ? 1 : 0;
}
