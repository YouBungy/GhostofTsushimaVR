#include "../mod/src/locomotion_action.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
 using namespace locomotion_action;
 UprightMemory m;m.bind(1,655,100);m.standingCm=168;m.runOn=true;m.fastAt=10;
 m.bind(1,655,100);assert(m.standingCm==168&&m.runOn);
 m.bind(2,634,100);assert(m.standingCm==0&&!m.runOn&&m.fastAt==0);
 m.standingCm=140;m.bind(1,655,100);assert(m.standingCm==0);
 m.standingCm=168;m.bind(1,655,120);assert(m.standingCm==0);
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
 // Real failing sequence: crouch starts upright, falls while stationary, then
 // moves. Neither endpoint may acquire the wounded-idle height hold.
 for(float speed: {0.f,.2f,1.5f})for(float height: {168.f,157.f,130.f,103.f,100.f})
   assert(!woundedIdleDip(0xE4491EA6552F722Full,1,speed,height,168));
 assert(woundedIdleDip(0xF493C570B1048D0Bull,1,0,115,162));
 assert(!woundedIdleDip(0xF493C570B1048D0Bull,1,2,115,162));
 assert(!woundedIdleDip(0xF493C570B1048D0Bull,6,0,115,162));
 assert(!woundedIdleDip(0xF493C570B1048D0Bull,1,0,115,129));
 {   // 22 Nov, the owner's second run: sprint (known) -> another launch's id at 6.0 m/s -> sprint again; then he slows
  locomotion_action::RunLatch latch; uint64_t t=1000;
  assert(!latch.step(false,true,6.f,t));                       // an unknown action alone never starts a run
  assert(latch.step(true,true,4.9f,t+=11) && latch.on);        // 0aab48eeb3e70b63
  for(int i=0;i<90;++i)assert(latch.step(false,true,6.f,t+=11));   // a1d1449af2a95cf1 / 2370580330e7bb16 for a second: still the run
  assert(latch.step(false,true,2.9f,t+=11) && latch.step(false,true,2.9f,t+=200));   // a stride's dip, under 0.25 s
  assert(latch.step(false,true,4.f,t+=11));
  assert(latch.step(false,true,2.1f,t+=11) && !latch.step(false,true,2.1f,t+=260) && !latch.on);   // he slowed: released
  assert(!latch.step(false,true,6.f,t+=11));                   // and not picked up again without a known running action
  assert(latch.step(true,true,5.f,t+=11) && !latch.step(false,false,6.f,t+=11) && !latch.on);     // a roll / another mode ends it at once
  locomotion_action::UprightMemory m; m.bind(1,655,100); m.sprint.step(true,true,5.f,1); m.bind(2,655,100); assert(!m.sprint.on);   // another rig starts clean
 }
 puts("PASS: roll survives child launches/stops; own stop, owner, epoch and mode cancellation; measured armed run/recovery");
}
