#include "../mod/src/fade_hold.h"
#include <cstdio>
int main() { const bool ok = fade_hold::selfTest(); std::printf("crawlspace fade (black while mode 7 runs, one turn as it ends; bars let it go; bounded): %s\n", ok ? "PASS" : "FAIL"); return ok ? 0 : 1; }
