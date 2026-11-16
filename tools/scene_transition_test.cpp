#include "../mod/src/scene_transition.h"
#include <cassert>
#include <cstdio>
int main(){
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
