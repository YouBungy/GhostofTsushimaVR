#include "../mod/src/menu_gesture.h"
#include <cstdio>
int main() { const bool ok = menu_gesture::selfTest(); std::printf("menu_gesture_test %s\n", ok ? "PASS" : "FAIL"); return ok ? 0 : 1; }
