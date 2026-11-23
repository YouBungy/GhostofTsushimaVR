#include "../mod/src/scene_transition.h"
#include <cassert>
#include <cstdio>
int main(){
 assert(scene_transition::interactiveScene(7,scene_transition::beachGetUp,true));
 assert(!scene_transition::interactiveScene(7,scene_transition::beachGetUp,false));
 assert(!scene_transition::interactiveScene(1,scene_transition::beachGetUp,true));
 assert(!scene_transition::interactiveScene(7,0xa9ab2a9dfdfa1978ULL,true)); // clash
 scene_transition::CinematicMode beach;
 assert(beach.step(6,false,1000));assert(!beach.step(1,false,2000));
 for(uint64_t t=7000;t<23000;t+=20)assert(beach.step(7,false,t,true));
 assert(beach.step(0,false,23000));assert(beach.step(6,false,23020));
 assert(!beach.step(1,false,24000));assert(!beach.step(7,true,25000));
 // Owner run: mode 6 -> 0 -> 2 -> 11, then head turns make bars vanish
 // for seconds. The old bars-gated mode 11 generated ten false exits.
 scene_transition::CinematicMode modes;
 assert(!modes.step(11,false,1000)); // unrelated mode 11 is not a scene
 assert(modes.step(6,false,2000));
 assert(modes.step(0,false,2030));
 assert(modes.step(2,false,2060));
 assert(modes.step(11,false,2090)); // native scene continuity, not visible bars
 scene_transition::Game scene;
 assert(scene.step(true,0,2090,false));
 for(uint64_t t=2120;t<20000;t+=30){
  assert(scene.step(modes.step(11,(t/900)%2,t),0,t,false));
  assert(scene.request==0); // head movement cannot request black
 }
 assert(modes.step(1,false,20000)); // transient inter-shot mode
 assert(modes.step(11,false,20030));
 assert(!modes.step(1,false,20200)); // sustained gameplay releases ownership
 assert(!scene.step(false,0,20200,false));assert(scene.request==1);
 assert(!modes.step(11,false,20300)); // no stale close-up ownership
 assert(modes.step(11,true,20400)); // standalone established close-up
 assert(!modes.step(15,false,20500)); // mount/other modes do not inherit it
 assert(!modes.step(11,false,20530));
 assert(modes.step(6,false,21000));
 assert(!modes.step(2,false,21400)); // bounded bridge cannot trap ownership
 assert(!modes.step(11,false,21430));
 scene_transition::CinematicYaw yaw;
 assert(yaw.step(false,true,30,90)==90);
 assert(yaw.step(true,true,30,90)==-30); // native shot, not the gameplay snap turn
 assert(yaw.step(true,true,45,-80)==-30); // free head motion, stable entry reference
 assert(yaw.step(false,true,45,-80)==-80); // gameplay compensation is preserved
 assert(yaw.step(true,false,NAN,90)==0); // no invalid reference is latched
 assert(yaw.step(true,true,-70,90)==70);
 // Recentring while a shot is active changes the coordinates of headRelative.
 // The shot must face the new forward, then permit relative head motion again.
 scene_transition::CinematicYaw recentered;
 assert(recentered.step(true,true,35,90,1)+35==0);
 assert(recentered.step(true,true,50,-80,1)+50==15);
 const float afterRecenter=recentered.step(true,true,0,-80,2);
 if(afterRecenter!=0){std::printf("FAIL cinematic recenter: stale heading %.1f degrees\n",afterRecenter);return 1;}
 assert(recentered.step(true,true,20,-80,2)+20==20);
 assert(recentered.step(true,false,NAN,-80,3)==0);
 assert(recentered.step(true,true,-25,-80,3)-25==0);
 assert(recentered.step(false,true,-25,70,3)==70);
 // A native camera cut can be a close shot (<3 m / <25 deg). Rebase once
 // from the engine's cut serial, even when the geometry heuristic misses it.
 scene_transition::CinematicYaw shots;
 assert(shots.step(true,true,10,90,1,1)==-10);
 assert(shots.step(true,true,65,90,1,1)==-10); // looking around, same shot
 assert(shots.step(true,true,65,90,1,2)==-65); // next authored shot faces front
 assert(shots.step(true,true,70,90,1,2)==-65); // head freedom remains
 scene_transition::Game g;scene_transition::Host h;assert(!g.step(false,0,1000,true));assert(!g.step(true,0,1010,true));auto r=g.request;assert(r);
 float a=0;for(int i=0;i<20;i++)a=h.step(r,0,1010+i*10);assert(a==1);assert(!g.step(true,r-1,1210,true));assert(g.step(true,r,1220,true));
 for(int i=0;i<60;i++)a=h.step(r,r,1220+i*10);assert(a==0);
 assert(g.step(false,r,1900,true));assert(!g.step(false,g.request,2100,true));
 assert(!g.step(true,0,2200,true));assert(g.step(true,0,3200,true)); // missing compositor never traps ownership forever
 // A short scene that reverses during fade-out must not apply its stale receipt.
 scene_transition::Game reverse;
 assert(!reverse.step(false,0,1000,true));
 assert(!reverse.step(true,0,1010,true));const auto first=reverse.request;
 assert(!reverse.step(false,first,1020,true));assert(reverse.request!=first);
 assert(!reverse.step(true,first,1030,true));
 assert(reverse.step(true,reverse.request,1040,true));
 // Zero is reserved for no transition, including after the sequence wraps.
 reverse.request=UINT32_MAX;
 assert(reverse.step(false,0,1050,true));assert(reverse.request==1);
 assert(!reverse.step(false,1,1060,true));
 scene_transition::Game absent;assert(!absent.step(false,0,1000,false));
 assert(absent.step(true,0,1010,false));
 puts("PASS scene fade: matching black receipt, stale/reversed receipt refusal, sequence wrap, settling, timeout and absent host");}
