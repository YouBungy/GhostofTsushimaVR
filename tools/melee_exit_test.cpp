// 29 Nov 22:40 (owner: "drop the extra 12 cm to 4 and make it 40 ms, not 120"). After a hit the blade must be clear of that enemy before it can
// hit him again (0.19.51). His 22:13 run: one hit at 8270109, then six recognised, fast-enough swings in 3.7 s refused "not clear of the enemy since
// the last touch" - at 30 game ticks a second, 12 cm beyond the contact margin for 120 ms is five samples in a row, and a close back-and-forth
// slash never gives that.
#include "melee.h"
#include <cstdio>
static int fails = 0; static void check(bool ok, const char *what) { if (!ok) { fails++; std::printf("FAIL: %s\n", what); } }
using namespace melee;
// one close exchange at 30 ticks a second: a slash through him, the blade carried `outCm` beyond the contact margin for `outTicks` ticks, a slash back
static int exchange(const Cfg &c, float outCm, int outTicks, uint32_t *notOut = nullptr) {
    Core m; Target T; T.id = 3; T.a = v3(100, 0, 0); T.b = v3(100, 0, 170); T.r = 30; T.reevalPass = true; Hit h[4]; uint64_t t = 1000; int hits = 0;
    auto blade = [&](float x) { return std::make_pair(v3(x, -60, 120), v3(x, 40, 120)); };
    const float lim = T.r + c.contactCm;
    for (float x = 20; x <= 100 + lim + outCm + 0.1f; x += 13.2f) { t += 33; T.swingAt = 1; auto b = blade(x); hits += m.step(t, b.first, b.second, &T, 1, c, h, 4); }   // 4 m/s through him and out the far side
    for (int i = 0; i < outTicks; i++) { t += 33; auto b = blade(100 + lim + outCm); m.step(t, b.first, b.second, &T, 1, c, h, 4); }                                  // the turn-round, that far out
    for (float x = 100 + lim + outCm; x >= 20; x -= 13.2f) { t += 33; T.swingAt = t; auto b = blade(x); hits += m.step(t, b.first, b.second, &T, 1, c, h, 4); }      // a new stroke back through him
    if (notOut) *notOut = m.notOut; return hits; }
int main() {
    Cfg now; check(now.exitCm == 4.0f && now.rearmMs == 40, "the settings' values when gotvr.ini has none: 4 cm, 40 ms");
    Cfg old = now; old.exitCm = 12.0f; old.rearmMs = 120;
    uint32_t no = 0;
    check(exchange(old, 8.0f, 2, &no) == 1 && no >= 1, "as it was (12 cm, 120 ms): a turn-round 8 cm clear for two ticks - the stroke back is refused (his six swings)");
    check(exchange(now, 8.0f, 2, &no) == 2 && no == 0, "now: the same exchange - the stroke back hits");
    check(exchange(now, 3.0f, 6) == 1, "3 cm beyond the contact margin is not clear, however long: still one hit");
    check(exchange(now, 8.0f, 0) == 1, "out and straight back in the next tick (under 40 ms clear): still one hit");
    {   // one pass can never hit twice, and sawing inside him gains nothing: unchanged
        Core m; Target T; T.id = 3; T.a = v3(100, 0, 0); T.b = v3(100, 0, 170); T.r = 30; T.reevalPass = true; Hit h[4]; uint64_t t = 1000; int hits = 0;
        auto blade = [&](float x) { return std::make_pair(v3(x, -60, 120), v3(x, 40, 120)); };
        for (float x = 20; x <= 110; x += 13.2f) { t += 33; T.swingAt = 1; auto b = blade(x); hits += m.step(t, b.first, b.second, &T, 1, now, h, 4); }
        for (int rep = 0; rep < 6; rep++) for (int i = 0; i < 4; i++) { t += 33; T.swingAt = t; auto b = blade(rep & 1 ? 85.0f + i * 10.0f : 115.0f - i * 10.0f); hits += m.step(t, b.first, b.second, &T, 1, now, h, 4); }
        check(hits == 1, "back and forth INSIDE him with a new stroke each way: one hit only");
    }
    std::printf("melee_exit_test: %d failure(s)\n", fails); return fails ? 1 : 0;
}
