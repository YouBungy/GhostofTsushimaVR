#pragma once
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <atomic>
namespace scene_transition {
// Owner's beach recording: this live native action waits on the sand for A,
// in controller mode 7, then hands off to mode 6. Ordinary mode-7 activities
// (including sword clashes) must not acquire a cinematic camera.
constexpr uint64_t beachGetUp=0x0ebdf766ebbdca76ULL;
inline bool interactiveScene(int mode,uint64_t action,bool live) {
 return mode==7&&live&&action==beachGetUp;
}
// A close-up (mode 11) can continue a scripted scene after mode 6 ends.
// Bars may establish that ownership, but their visibility is head dependent:
// losing them is not a scene exit. Release on a real mode change, retaining
// only the already-observed short inter-shot mode 1/0/2 bridges.
struct CinematicMode {
 std::atomic<uint64_t> lastScene{0}, lastCloseup{0};
 bool step(int mode,bool bars,uint64_t now,bool interactive=false) {
  const auto scene=lastScene.load(),closeup=lastCloseup.load();
  const bool recent=scene&&now>=scene&&now-scene<400;
  if(mode==6||interactive){lastScene=now;lastCloseup=0;return true;}
  if(mode==11&&(bars||closeup||recent)){lastScene=now;lastCloseup=now;return true;}
  if(mode==1&&closeup&&now>=closeup&&now-closeup<120)return true;
  if((mode==0||mode==2)&&recent)return true;
  lastScene=0;lastCloseup=0;return false;
 }
};
// Cinematic camera yaw belongs to the native shot. Gameplay turn compensation
// must not rotate that shot. Head motion remains relative to cinematic entry.
struct CinematicYaw {
 bool active=false; float entry=0; uint32_t reference=0;uint64_t shot=0;
 float step(bool cinematic,bool valid,float headRelative,float gameplayHold,uint32_t referenceRevision=0,uint64_t shotRevision=0) {
  if(!cinematic){active=false;return gameplayHold;}
  // Entry is expressed in the recenter reference's coordinates. A yaw
  // recenter invalidates it; position-only recentering does not.
  if(reference!=referenceRevision||shot!=shotRevision)active=false;
  if(!active&&valid&&std::isfinite(headRelative)){entry=headRelative;reference=referenceRevision;shot=shotRevision;active=true;}
  return active?-entry:0.f;
 }
};
// Game waits for the host's submitted opaque frame before changing ownership.
struct Game {
 bool initialized=false,current=false,wanted=false;uint32_t request=0;uint64_t since=0;
 bool step(bool target,uint32_t black,uint64_t now,bool host) {
  if(!initialized){initialized=true;current=wanted=target;return current;}
  if(target!=wanted){wanted=target;if(++request==0)++request;since=now;}
  if(current!=wanted&&(black==request||!host||now-since>=1000))current=wanted;
  return current;
 }
};
struct Host {
 uint32_t request=0;float alpha=0;uint64_t last=0,appliedAt=0;bool appliedSeen=false;
 float step(uint32_t req,uint32_t applied,uint64_t now){
  const float dt=last&&now>=last?std::min(.05f,(now-last)*.001f):0;last=now;
  if(req!=request){request=req;appliedAt=0;appliedSeen=false;}
  if(!req){alpha=0;return alpha;}
  if(applied==req&&!appliedSeen){appliedSeen=true;appliedAt=now;}
  const bool dark=!appliedSeen||now-appliedAt<150;
  alpha=std::clamp(alpha+(dark?dt/.15f:-dt/.20f),0.f,1.f);return alpha;
 }
};
}
