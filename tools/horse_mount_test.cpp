#include "../mod/src/horse_mount.h"
#include <cstdio>
int main() { const bool ok = horse_mount::selfTest(); std::printf("horse mount (Jin's mode 15 from on foot; the seat, the black, one recentre; no mount from a load, a cutscene or a horse's jump): %s\n", ok ? "PASS" : "FAIL"); return ok ? 0 : 1; }
