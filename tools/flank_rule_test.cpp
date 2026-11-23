// The dodge-then-flank rule (flank_rule.h): which touches lose the enemy's attack invulnerability.
#include "flank_rule.h"
#include <cstdio>
static int fails = 0; static void c(bool ok, const char *what) { if (!ok) { fails++; printf("FAIL %s\n", what); } }
int main() {
    using namespace flank_rule;
    // an enemy at (100, 200) facing +x
    const float m[16] = {1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  100, 200, 0, 1};
    const float front[3] = {300, 200, 0}, side[3] = {100, 400, 0}, behind[3] = {-50, 200, 0}, diag[3] = {200, 300, 50}, same[3] = {100, 200, 0};
    c(std::fabs(offFrontDeg(m, front)) < 0.5f, "straight in front = 0 deg");
    c(std::fabs(offFrontDeg(m, side) - 90.0f) < 0.5f, "to its side = 90 deg");
    c(std::fabs(offFrontDeg(m, behind) - 180.0f) < 0.5f, "behind it = 180 deg");
    c(std::fabs(offFrontDeg(m, diag) - 45.0f) < 0.5f, "height does not count: 45 deg");
    c(std::isnan(offFrontDeg(m, same)) && std::isnan(offFrontDeg(nullptr, front)), "no direction = not a number");
    c(!open(true, 1000, 2000, 3000, 20.0f, 60.0f), "in front of it after a dodge: still protected");
    c(open(true, 1000, 2000, 3000, 60.0f, 60.0f) && open(true, 1000, 4000, 3000, 170.0f, 60.0f), "to its side / behind it within the time: open");
    c(!open(true, 1000, 4001, 3000, 170.0f, 60.0f), "after the time: protected again");
    c(!open(true, 0, 2000, 3000, 170.0f, 60.0f), "no dodge at all: protected");
    c(!open(false, 1000, 2000, 3000, 170.0f, 60.0f), "the rule switched off: protected");
    c(!open(true, 3000, 2000, 3000, 170.0f, 60.0f), "a dodge time ahead of now: protected");
    c(!open(true, 1000, 2000, 3000, NAN, 60.0f), "no direction: protected");
    // 23 Nov: only the enemy that was attacking the player when he dodged
    c(marks(1000, 1000, 400, true) && marks(1000, 1400, 400, true), "attacking the player at the dodge / just after the press: marked");
    c(!marks(1000, 1401, 400, true) && !marks(1000, 1200, 400, false) && !marks(0, 1200, 400, true), "attacking only later, not attacking, no dodge: not marked");
    c(dropDuring(true, true, 1000, 1000, 700) && dropDuring(true, true, 1000, 1699, 700), "the marked enemy during the dodge: the touch is not delivered");
    c(!dropDuring(true, true, 1000, 1700, 700), "the dodge is over: touches count again");
    c(!dropDuring(true, false, 1000, 1200, 700), "another enemy during the dodge: touched as always");
    c(!dropDuring(false, true, 1000, 1200, 700) && !dropDuring(true, true, 0, 1200, 700), "the rule off / no dodge: touched as always");
    c(openFor(true, true, 1000, 1700, 700, 3000, 120.0f, 60.0f) && openFor(true, true, 1000, 4000, 700, 3000, 120.0f, 60.0f), "the marked enemy, after the dodge, from its side: open");
    c(!openFor(true, false, 1000, 2000, 700, 3000, 170.0f, 60.0f), "an enemy that was NOT attacking you when you dodged: still protected, even from behind");
    c(!openFor(true, true, 1000, 2000, 700, 3000, 20.0f, 60.0f), "the marked enemy from its front: still protected");
    c(!openFor(true, true, 1000, 4001, 700, 3000, 170.0f, 60.0f), "the marked enemy after the time: protected again");
    // 23 Nov 02:06: a real swing of the player's hand is not the accident the dodge part is for
    c(!dropDuring(true, true, 1000, 1079, 700, true) && !dropDuring(true, true, 1000, 1563, 700, true), "a real swing during the dodge: the touch counts");
    c(dropDuring(true, true, 1000, 1203, 700, false), "no swing during the dodge (the blade carried through): still not delivered");
    c(openFor(true, true, 1000, 1110, 700, 3000, 120.0f, 60.0f, true), "a real swing from its side during the dodge: goes through its attack at once");
    c(!openFor(true, true, 1000, 1110, 700, 3000, 120.0f, 60.0f, false), "no real swing during the dodge: the flank part still waits for the dodge");
    c(!openFor(true, true, 1000, 1110, 700, 3000, 20.0f, 60.0f, true), "a real swing from its front during the dodge: its attack still protects it");
    c(!openFor(true, false, 1000, 1110, 700, 3000, 170.0f, 60.0f, true), "a real swing at an enemy that was not attacking you: unchanged");
    if (!fails) printf("Dodge-then-flank: only a touch from the side or behind, within the time after a dodge, ignores the attack invulnerability PASS\n");
    return fails ? 1 : 0;
}
