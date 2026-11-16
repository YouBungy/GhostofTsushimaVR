#include "../mod/src/rein_follow.h"
#include <cstdio>
int main() { const bool ok = rein_follow::selfTest(); std::printf("rein follow (a joint of the horse that comes along with a moving hand is a rein end; a mane joint the hand passes is not; the right end goes to the left hand, both to the rest with the bow): %s\n", ok ? "PASS" : "FAIL"); return ok ? 0 : 1; }
