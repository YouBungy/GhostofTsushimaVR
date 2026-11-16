#include "../mod/src/wipe.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){assert(wipe::selfTest());assert(bowg::selfTest());
 for(unsigned dt:{11u,22u,33u}){
  wipe::Rig r;r.c.enterCm=14;r.c.leaveCm=22;r.in.crook[0]=100;
  r.blade(10,0);r.at(1000); // tip 18cm short
  r.blade(48,0);r.at(1000+dt); // tip crosses and ends 20cm past: old endpoint test missed it
  assert(r.o.entered&&r.o.onRail);
  r.blade(100,0);r.at(1000+2*dt);assert(r.o.done);
 }
 {wipe::Rig r;r.in.crook[0]=100;r.blade(24,0);r.at(1000);r.blade(40,0);r.at(1500);assert(!r.o.entered);}
 {wipe::Rig r;r.in.crook[0]=100;r.in.rightGrip=false;r.blade(24,0);r.at(1000);r.in.rightGrip=true;r.blade(30,0);r.at(1011);assert(!r.o.entered);}
 for(int hz:{30,60,90,120}){
   auto trial=[&](bool combat,bool translate){clean_flick::State f;int count=0;float p[3]{},q[4]{0,0,0,1};
     for(int ms=1000,seq=0;ms<4000;ms+=1000/hz,seq++){
       float angle=ms<1500?0:ms<1640?(ms-1500)*.007f:.98f;
       q[0]=sinf(angle*.5f);q[3]=cosf(angle*.5f);p[0]=translate?angle*.5f:0;
       count+=f.step(seq,ms,q,p,!combat);
       assert(!f.step(seq,ms,q,p,!combat)); // repeated XInput poll cannot retrigger
     }return count;};
   assert(trial(false,false)==1);assert(trial(true,false)==0);assert(trial(false,true)==0);
 }
 puts("PASS gestures: legacy safety cases, swept elbow entry across tick rates, no stale/dropout entry");}
