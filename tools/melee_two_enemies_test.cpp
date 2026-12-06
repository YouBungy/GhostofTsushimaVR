// 30 Nov 14:09 (owner, after a fight in which 34 of 141 blade contacts gave no blow because the swing had already hit another enemy: "Remove the one
// enemy per swing rule FOR SURE"; "WE NEED TO MAKE SURE ENEMY INVULNERABILITY IS PER-ENEMY, NOT JUST GENERALLY"). gotvr.cpp sets Cfg::oneTarget 0.
// One sweep through two enemies standing side by side: each is cut once. What protects ONE enemy from the same swing twice is unchanged.
#include "melee.h"
#include <cstdio>
static int fails = 0; static void check(bool ok, const char *what) { if (!ok) { fails++; std::printf("FAIL: %s\n", what); } }
using namespace melee;
struct Run { int a = 0, b = 0; uint32_t other = 0, cooling = 0; };
// the blade sweeps along x at 4 m/s (30 ticks a second) through A at x = 100 and B at x = gap further on, one stroke
static Run sweep(const Cfg &c, float gap, bool back = false) {
    Core m; Target T[2]; for (int i = 0; i < 2; i++) { T[i].id = 3 + i; T[i].a = v3(100 + gap * i, 0, 0); T[i].b = v3(100 + gap * i, 0, 170); T[i].r = 30; T[i].reevalPass = true; T[i].swingAt = 1; }
    Hit h[4]; uint64_t t = 1000; Run r; auto blade = [&](float x) { return std::make_pair(v3(x, -60, 120), v3(x, 40, 120)); };
    auto count = [&](int n) { for (int i = 0; i < n; i++) (h[i].target == 3 ? r.a : r.b)++; };
    for (float x = 20; x <= 100 + gap + 60; x += 13.2f) { t += 33; auto b = blade(x); count(m.step(t, b.first, b.second, T, 2, c, h, 4)); }
    if (back) { for (int i = 0; i < 4; i++) { t += 33; auto b = blade(100 + gap + 60); m.step(t, b.first, b.second, T, 2, c, h, 4); }
        for (int i = 0; i < 2; i++) T[i].swingAt = t;                                                     // a new stroke, back through both
        for (float x = 100 + gap + 60; x >= 20; x -= 13.2f) { t += 33; auto b = blade(x); count(m.step(t, b.first, b.second, T, 2, c, h, 4)); } }
    r.other = m.otherTarget; r.cooling = m.cooling; return r; }
int main() {
    Cfg rule; check(rule.oneTarget == 1, "the struct's own default is still the 0.19.52 rule (its self-test stands); the game's settings switch it off");
    Run was = sweep(rule, 70.0f); check(was.a == 1 && was.b == 0 && was.other >= 1, "as it was: one sweep through two enemies 70 cm apart - the first cut, the second silently not");
    Cfg now = rule; now.oneTarget = 0;
    Run r = sweep(now, 70.0f); check(r.a == 1 && r.b == 1 && r.other == 0 && r.cooling == 0, "now: the same sweep cuts each of them once (the second 0.17 s after the first - inside the old 220 ms pause)");
    r = sweep(now, 20.0f); check(r.a == 1 && r.b == 1, "two enemies almost in one place: both, once each");
    r = sweep(now, 70.0f, true); check(r.a == 2 && r.b == 2, "the stroke back (a new swing, the blade clear of both in between): each once more");
    {   // ONE enemy is still protected from the same swing: sawing inside him, and the pause for that enemy, are unchanged
        Core m; Target T; T.id = 3; T.a = v3(100, 0, 0); T.b = v3(100, 0, 170); T.r = 30; T.reevalPass = true; Hit h[4]; uint64_t t = 1000; int hits = 0;
        auto blade = [&](float x) { return std::make_pair(v3(x, -60, 120), v3(x, 40, 120)); };
        for (float x = 20; x <= 110; x += 13.2f) { t += 33; T.swingAt = 1; auto b = blade(x); hits += m.step(t, b.first, b.second, &T, 1, now, h, 4); }
        for (int rep = 0; rep < 6; rep++) for (int i = 0; i < 4; i++) { t += 33; T.swingAt = 1; auto b = blade(rep & 1 ? 85.0f + i * 10.0f : 115.0f - i * 10.0f); hits += m.step(t, b.first, b.second, &T, 1, now, h, 4); }
        check(hits == 1, "one enemy, one swing, the blade sawing inside him: one hit only");
    }
    {   // 30 Nov 16:00 his run: one stroke through a guarding enemy's body AND its shield arm (a second shape with its own id) cut him twice, 63 ms apart
        for (int pass = 0; pass < 2; pass++) { Core m; Target T[2]; T[0].id = 3; T[0].a = v3(100, 0, 0); T[0].b = v3(100, 0, 170); T[0].r = 30; T[1] = T[0]; T[1].id = 1003; T[1].a = v3(60, 0, 90); T[1].b = v3(60, 0, 150); T[1].r = 24; if (pass) T[1].owner = 3;
            for (int i = 0; i < 2; i++) { T[i].reevalPass = true; T[i].swingAt = 1; } Hit h[4]; uint64_t t = 1000; int hits = 0, dropped = 0;
            auto blade = [&](float x) { return std::make_pair(v3(x, -60, 120), v3(x, 40, 120)); };
            for (float x = -20; x <= 170; x += 13.2f) { t += 33; auto b = blade(x); hits += m.step(t, b.first, b.second, T, 2, now, h, 4); }
            if (!pass) check(hits == 2, "as it was: the shield shape with no owner - the enemy is cut twice by one stroke"); else check(hits == 1, "now: the shield arm belongs to the enemy - one stroke, one cut");
            (void)dropped; }
        // a touch on the shield arm that is thrown away (unhit) gives the pause back for the body too
        Core m; Target T[2]; T[0].id = 3; T[0].a = v3(100, 0, 0); T[0].b = v3(100, 0, 170); T[0].r = 30; T[1] = T[0]; T[1].id = 1003; T[1].owner = 3; T[1].a = v3(60, 0, 90); T[1].b = v3(60, 0, 150); T[1].r = 24;
        for (int i = 0; i < 2; i++) { T[i].reevalPass = true; T[i].swingAt = 1; } Hit h[4]; uint64_t t = 1000; int body = 0, shield = 0;
        auto blade = [&](float x) { return std::make_pair(v3(x, -60, 120), v3(x, 40, 120)); };
        for (float x = -20; x <= 170; x += 13.2f) { t += 33; auto b = blade(x); const int n = m.step(t, b.first, b.second, T, 2, now, h, 4); for (int i = 0; i < n; i++) { if (h[i].target == 1003) { shield++; m.unhit(1003, t, 0); } else body++; } }
        check(shield >= 1 && body == 1, "the shield touch thrown away: the body is still cut by that stroke"); }
    {
        Core blade; Cfg c; Target enemies[3]{};
        enemies[0].id=3; enemies[0].a=v3(100,-5,25); enemies[0].b=v3(100,-5,170); enemies[0].r=25;
        enemies[1]=enemies[0]; enemies[1].id=4; enemies[1].a.y=enemies[1].b.y=168;
        enemies[2]=enemies[0]; enemies[2].id=1003; enemies[2].owner=3;
        blade.hn=1; blade.hms[0]=100; blade.hbOk[0]=true;
        blade.hg[0]=v3(35,-30,100); blade.ht[0]=v3(35,45,100);
        const V3 g=v3(58,-30,100), t=v3(58,45,100);
        check(blade.guardTarget(120,g,t,{},enemies,3,c,60)==3,"only approaching actor including its shield");
        check(blade.guardTarget(120,g,t,v3(23,0,0),enemies,3,c,60)==-1,"whole-player translation is not an approach");
        check(blade.guardTarget(500,g,t,{},enemies,3,c,60)==-1,"stale blade movement cannot select another target");
        enemies[1].a.y=enemies[1].b.y=24;
        check(blade.guardTarget(120,g,t,{},enemies,3,c,60)==-1,"two bodies on path: no untargeted native button");
    }
    std::printf("melee_two_enemies_test: %d failure(s)\n", fails); return fails ? 1 : 0;
}
