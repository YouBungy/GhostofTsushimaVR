#include "blow_times.h"
#include "blow_times_seed.h"
#include <cstdio>
static int failures = 0;
static void check(bool ok, const char *what) { if (!ok) { failures++; std::printf("FAIL: %s\n", what); } }
int main() {
    blow_times::Table t;
    check(t.get(0x5aaff71d1cecac23ull, 900) == 900, "an attack never defended: the 900 ms guess");
    check(t.learn(0x5aaff71d1cecac23ull, 1000) && t.get(0x5aaff71d1cecac23ull, 900) == 1000, "his log: the first defended blow 1000 ms after the first ask - kept, worth saving");
    check(!t.learn(0x5aaff71d1cecac23ull, 1047) && t.get(0x5aaff71d1cecac23ull, 900) == 1015, "the next one (1047) moves it a third of the way: 1015, too small a change to save");
    check(t.learn(0x5aaff71d1cecac23ull, 1400), "a change of 30 ms or more is saved");
    check(!t.learn(0, 800) && !t.learn(7, 100) && !t.learn(7, 9000) && t.get(7, 900) == 900, "no attack id, under 0.25 s, over 4 s: not learned");
    check(t.learn(0xb345122913721651ull, 422) && t.get(0xb345122913721651ull, 900) == 422, "a quick attack has its own time");
    // saved and loaded: the last line of an attack wins
    FILE *f = std::tmpfile(); blow_times::Table::line(f, 0x11, 800); blow_times::Table::line(f, 0x22, 375); blow_times::Table::line(f, 0x11, 950); std::fprintf(f, "garbage\n"); blow_times::Table::line(f, 0x33, 600);
    std::rewind(f); blow_times::Table u; check(u.load(f) == 3 && u.get(0x11, 900) == 950 && u.get(0x22, 900) == 375 && u.get(0x33, 900) == 900, "loaded: the last line wins, reading stops at a broken line"); std::fclose(f);
    static blow_times::Table big; for (int i = 1; i <= 1500; i++) big.learn((uint64_t)i, 500 + i); check(big.n == 1024 && big.get(1500, 900) == 2000 && big.get(600, 900) == 1100 && big.get(1, 900) == 900, "room for 1024 attack types; past that the oldest make room");
    static blow_times::Table sd; for (int k = 0; k < blow_times::kSeedN; k++) sd.set(blow_times::kSeed[k].atk, blow_times::kSeed[k].ms);
    check(blow_times::kSeedN >= 20 && sd.n == blow_times::kSeedN, "the built-in table: every id once, every time inside 250 - 4000 ms");
    check(sd.get(0x5aaff71d1cecac23ull, 900) == 1163 && sd.get(0xb345122913721651ull, 900) == 453, "the built-in table: the common attack 1163 ms (24 blows in the logs), the quick blue one 453 ms (10)");
    check(sd.learn(0xb345122913721651ull, 422) == false && sd.get(0xb345122913721651ull, 900) == 442, "what a player learns moves a built-in time like any other");
    std::printf("blow times: %d failures\n", failures); return failures ? 1 : 0;
}
