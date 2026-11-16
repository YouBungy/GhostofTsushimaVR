#include "../mod/src/locomotion_action.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace locomotion_action;
 Roll r;r.launch(1,10,rollId,3);assert(r.active(10,16,3));
 // A directional child is launched during a roll; its stop is not the roll's stop.
 r.launch(2,10,0xA1D1449AF2A95CF1ull,3);r.stop(2);assert(r.active(10,16,3));
 assert(!r.active(11,16,3)&&!r.active(10,1,3)&&!r.active(10,16,4));
 r.stop(1);assert(!r.active(10,16,3));
 r.launch(1,10,rollId,3);r.mode(11,1);assert(r.active(10,16,3));
 r.mode(10,1);assert(!r.active(10,16,3));
 r.mode(10,16);assert(!r.active(10,16,3)); // A later dodge cannot inherit a cancelled roll.
 r.launch(1,10,0x913D73B9FD1EB335ull,3);assert(!r.active(10,16,3));
 r.launch(1,10,rollId,4);assert(r.active(10,16,4));
 assert(running(0x0AAB48EEB3E70B63ull)&&running(0x0F9E2026ECF871CEull));
 assert(!running(rollId)&&!running(0x913D73B9FD1EB335ull));
 assert(recovery(0x82C9ECB17BE316F9ull));
 r.launch(1,10,rollId,4);r.launch(1,10,0x913D73B9FD1EB335ull,4);
 assert(!r.active(10,16,4)); // Same address reused by a non-roll cannot retain the old roll.
 r.launch(1,10,rollId,4);r.launch(2,11,123,4);assert(!r.active(10,16,4));
 puts("PASS: roll survives child launches/stops; own stop, owner, epoch and mode cancellation; measured armed run/recovery");
}
