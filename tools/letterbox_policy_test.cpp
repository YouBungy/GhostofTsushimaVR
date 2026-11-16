// The game's own cutscene letterbox rect made larger (letterbox_policy.h).
#include "../mod/src/letterbox_policy.h"
#include <cstdio>
static int fails = 0;
static void chk(bool v, const char *w) { if (!v) { std::printf("FAIL: %s\n", w); fails++; } }
static bool near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
int main() {
    using namespace letterbox; float o[4];
    { const float r[4] = {-1, -0.758f, 1, 0.758f};   // the engine's 2.35:1 shot (ADDR-127)
      chk(scale(r, 1.5f, o) && near(o[0], -1) && near(o[2], 1) && near(o[1], -0.637f) && near(o[3], 0.637f), "1.5x: each bar 12.1 % -> 18.15 % of the height");
      chk(o[3] > 0.3f && o[3] < 0.99f, "still inside the mod's own letterbox test (0.3 < top < 0.99)");
      chk(!scale(r, 1.0f, o) && o[1] == r[1] && o[3] == r[3], "1.0 = the game's own bars, untouched");
      chk(!scale(r, 0.5f, o) && o[3] == r[3], "never smaller than the game's"); }
    { const float full[4] = {-1, -1, 1, 1}; chk(!scale(full, 1.5f, o) && o[1] == -1 && o[3] == 1, "a cutscene WITHOUT bars: nothing is added"); }
    { const float side[4] = {-0.5f, -0.758f, 0.5f, 0.758f}; chk(!scale(side, 1.5f, o) && o[0] == -0.5f, "not full width: some other rect, left alone"); }
    { const float thick[4] = {-1, -0.5f, 1, 0.5f}; chk(scale(thick, 1.5f, o) && near(o[3], 0.4f) && near(o[1], -0.4f), "thick bars: capped so 40 % of the height stays picture");
      chk(scale(thick, 100.0f, o) && near(o[3] - o[1], 0.8f), "a silly scale: the same cap"); }
    { const float top[4] = {-1, -1, 1, 0.8f}; chk(scale(top, 1.5f, o) && near(o[3], 0.7f) && o[1] == -1, "a bar at the top only: only it grows"); }
    { const float bad[4] = {-1, 0.5f, 1, -0.5f}; chk(!scale(bad, 1.5f, o), "upside down: left alone");
      const float nan[4] = {-1, std::nanf(""), 1, 0.758f}; chk(!scale(nan, 1.5f, o), "bad numbers: left alone");
      const float r[4] = {-1, -0.758f, 1, 0.758f}; chk(!scale(r, std::nanf(""), o) && o[3] == r[3], "a bad scale: left alone"); }
    std::printf("letterbox_policy_test: %s\n", fails ? "FAIL" : "PASS"); return fails ? 1 : 0;
}
