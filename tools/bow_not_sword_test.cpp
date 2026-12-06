// 29 Nov 23:05 (owner: "CHANGE THE BOW BEING OUT ON HORSEBACK COUNTING AS THE SWORD OUT"). bow_not_sword.h has the story.
#include "bow_not_sword.h"
#include <cstdio>
static int fails = 0; static void check(bool ok, const char *what) { if (!ok) { fails++; std::printf("FAIL: %s\n", what); } }
using bow_not_sword::Track;
int main() {
    {   // his ride: the bow taken at 10740796, the joint "out" from 10740812 to 10755968, the bow put away at 10755765
        Track t; bool wasGd = false; uint64_t since = 0; int outSeen = 0;
        for (uint64_t now = 10740000; now <= 10760000; now += 16) { const bool bow = now >= 10740796 && now < 10755765, joint = now >= 10740812 && now < 10755968;
            bool gd = joint; if (gd && !wasGd) since = now;
            if (t.step(gd, wasGd, since, bow, true, true, 0, now)) { gd = false; since = 0; }
            if (gd) outSeen++; wasGd = gd; }
        check(outSeen == 0, "his mounted bow: the joint off its park for 15 s is never the sword out, nor the 200 ms it takes to go back"); }
    {   // the bow seen one pose AFTER the joint moved: still the bow's
        Track t; check(!t.step(true, false, 1000, false, true, true, 0, 1000) , "no bow yet: the joint out is the sword out (as before)");
        check(t.step(true, true, 1000, true, true, true, 0, 1016), "the bow up 16 ms later: that 'out' was the bow's pose"); }
    {   // a sword that was really out before the bow came up is left alone
        Track t; check(!t.step(true, true, 1000, true, true, true, 0, 9000), "out for 8 s before the bow: still the sword (the game puts it away itself)");
        check(!t.step(true, true, 1000, true, true, true, 0, 9016), "... on the next pose too"); }
    {   // on foot, a drawn katana, a draw asked for: never
        Track t; check(!t.step(true, false, 0, true, false, true, 0, 5000), "on foot the rule does nothing");
        Track u; check(!u.step(true, false, 0, true, true, false, 0, 5000), "your katana drawn / in the hand: the game's sword out is real");
        Track v; v.step(false, false, 0, true, true, true, 0, 5000); check(!v.step(true, false, 0, true, true, true, 5500, 6000), "a draw asked of the game after the bow came up: real");
        Track w; w.step(false, false, 0, true, true, true, 0, 5000); check(w.step(true, false, 0, true, true, true, 3000, 6000), "a draw asked long before the bow: not that draw"); }
    {   // after the bow: 1.5 s for the joint to go home, then the sword's own rules again; the bow taken again starts a new time
        Track t; t.step(false, false, 0, true, true, true, 0, 1000);
        check(t.step(true, false, 0, false, true, true, 0, 2400) && !t.step(true, false, 0, false, true, true, 0, 2600), "1.5 s after the bow, not longer");
        check(!t.step(false, false, 0, false, true, true, 0, 2700), "the joint at its park: nothing to say");
        t.step(false, false, 0, true, true, true, 0, 9000); check(t.bowFrom == 9000, "the bow taken again: its own time"); }
    std::printf("bow_not_sword_test: %d failure(s)\n", fails); return fails ? 1 : 0;
}
