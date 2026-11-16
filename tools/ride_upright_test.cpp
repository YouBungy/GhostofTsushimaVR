#include "../mod/src/ride_upright.h"
#include <cstdio>
int main() { const bool ok = ride_upright::selfTest(); std::printf("ride upright (the seated lean is learned, a sprint lean is taken out of the upper body about the pelvis, it fades in and out, a fall is left alone): %s\n", ok ? "PASS" : "FAIL"); return ok ? 0 : 1; }
