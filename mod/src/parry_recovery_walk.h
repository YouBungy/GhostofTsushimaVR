#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "combat_policy.h"

namespace parry_recovery_walk {
// This action also occurs after a roll. Require an independent, accepted melee
// parry on this exact mode entry, and a live action, never the last hash alone.
constexpr uint64_t recovery=0xa1d13458236f7621ULL;
// Alternate-eye calls into the game again with a frozen clock. Its replayed
// input cannot replace (or refresh the age of) a real constrained request.
// The live consumer can precede the producer by one simulation in both modes.
// A native speed limit does not own the heading. A true directional
// constraint must survive even an abrupt head or controller turn.
inline unsigned inputSource(bool changed,const float* before,const float* after){
    if(!changed)return 1u;
    const float dot=before[0]*after[0]+before[1]*after[1];
    const float cross=before[0]*after[1]-before[1]*after[0];
    if(!(dot>1.e-8f) || !std::isfinite(dot) || !std::isfinite(cross))return 2u;
    return std::fabs(cross)<=1.e-5f*dot?1u:2u;
}
struct LiveInput {
    combat_policy::MoveRequest request{};
    uint64_t simulation=0,rig=0;
    // 0 unknown, 1 native pass-through, 2 native constrained heading.
    unsigned source=0;
    void observe(const combat_policy::MoveRequest &native,uint64_t sim,uint64_t epoch,bool frozen,unsigned provenance=0){
        if(frozen)return;
        request=native;simulation=sim;rig=epoch;source=provenance;
    }
    bool current(uint64_t sim,uint64_t epoch,bool frozen)const{
        return !frozen && rig && rig==epoch && sim>=simulation && sim-simulation<=1;
    }
};
// Same actor-action caller (B1B7B1), different requests. B1B3B1/B1B3D7
// select 0x0b/0x09, B19FFE, B1B65D and B1B689 can add individual flags.
// Preserve the exact draw path. Never accept root-bypass (0x80/0x100)
// or a request without both ordinary movement checks (0x01 and 0x08).
inline bool recoveryRequest(uint32_t flags){
    const uint32_t base=flags&~0x1a00u;
    return base==0x3bu || base==0x0bu || base==0x09u;
}
// Dec 6 13:11. The same action request occurred after both regular and
// presented draws. This identifies the movement packet, never a parry.
constexpr uint32_t observedPacket=0x209;
// A preceding block can keep the same mode active through the next parry.
// Remember the exact entry at native acceptance, scoped to this actor/load.
struct Witness {
    uint64_t at=0,entry=0,rig=0;
    uintptr_t hero=0;
    uint32_t scene=0;
    // A long GPU wait advances the wall clock but not this animation.
    // Bind once and never adopt a later launch, even on pointer reuse.
    uintptr_t instance=0;
    uint64_t launched=0;
    void launch(uintptr_t ptr,uint64_t id,uint64_t when){
        if(!at)return;
        if(instance){*this={};return;}
        if(ptr && id==recovery && when>=at){instance=ptr;launched=when;}
    }
    bool matches(uintptr_t ptr,uint64_t when,uint64_t entered)const{
        return ptr && ptr==instance && when && when==launched && entry && entry==entered;
    }
    bool current(uint64_t accepted,uint64_t epoch,uintptr_t actor,uint32_t render)const{
        return at && at==accepted && rig && rig==epoch && hero && hero==actor && scene==render;
    }
};
inline bool eligible(uint32_t flags,bool presented) {
    return flags==observedPacket || (presented && recoveryRequest(flags));
}
inline bool owns(uint64_t now,uint64_t parry,uint64_t entered,uint64_t action,
                 uint64_t launched,uint64_t stopped,uint64_t interrupt,uint32_t flags=0,
                 uint64_t witnessedEntry=0) {
    // The actual game packet and live animation decide when a step is
    // needed. Never adopt a pre-existing block for the legacy draw variants.
    const bool sameEntry=entered==witnessedEntry;
    return parry && entered && launched>=parry && entered<=now && launched<=now &&
        (entered==parry || (sameEntry && flags==observedPacket)) &&
        action==recovery && !stopped && interrupt<parry;
}
// Only the witnessed melee recovery uses this gait. Obtain the walking
// curve and entry velocity from the same native descriptor as ordinary
// locomotion. Do not carry velocity between characters or over a gap.
struct WalkingSample {
    uintptr_t actor=0;
    uint64_t rig=0;
    uint32_t tick=0;
    float vx=0,vy=0,top=0;
    void observe(uintptr_t owner,uint64_t epoch,uint32_t time,float x,float y,float high,float units){
        if(!owner||!epoch||!(units>0)||!(std::hypot(x,y)<units*9.f))return;
        actor=owner;rig=epoch;tick=time;vx=x;vy=y;
        top=high>=units*2.f && high<=units*6.f?high:0.f;
    }
};
struct State {
    uint64_t last=0,walk=0,blocked=0,suppliedAt=0;
    uint32_t tick=0,walkTick=0;
    uint64_t walkSimulation=0;
    float previousX=0,previousY=0,expected=0,heading=0;
    float pace=0;
    uint64_t simulation=0;
    // A single native request at mode entry says nothing about later
    // ticks. Yield on the tick which already has a native walk owner.
    void nativeWalk(uint64_t parry,uint32_t clock,uint64_t sim=0) {walk=parry;walkTick=clock;walkSimulation=sim;}
};
// A residual float at the end of a stop is not a walking step. Compare
// distance and velocity in the same units rather than testing raw bits.
inline bool movingPair(const float *xy,float epsilon){
    return !xy || !(std::hypot(xy[0],xy[1])<=epsilon);
}
inline bool requestMoving(const unsigned char *request,float epsilon=0.f,float seconds=0.f){
    if(!request)return true;
    for(unsigned offset:{0x20u,0x40u,0x60u,0x80u}){
        float xy[2];std::memcpy(xy,request+offset,sizeof xy);
        if(movingPair(xy,offset==0x20 || offset==0x60 ? epsilon*seconds:epsilon))return true;
    }
    return false;
}
// Like the training gait path, distinguish a walk call from actual travel.
// An unobserved native sample is still treated as occupied.
struct WalkProbe {
    const void *owner=nullptr;
    bool read=false,moved=false;
    float epsilon=0,dt=0;
    void observe(const void *state,const float *delta,const float *velocity){
        if(!owner || state!=owner || !delta || !velocity)return;
        read=true;
        moved |= movingPair(delta,epsilon*dt) || movingPair(velocity,epsilon);
    }
    bool occupied()const{return !read || moved;}
};
struct Decision {
    const char* reason="no matching root read";
    float proposed=-1,dt=0,headingAgreement=-2,forward=-100,command=0;
    int entryOffset=0;
};
struct Step {
    Decision decision{};
    unsigned char *request=nullptr;
    uint64_t parry=0,now=0;
    uint64_t launched=0;
    uintptr_t actionPtr=0;
    uint32_t tick=0;
    float x=0,y=0,dt=0,angle=0,amount=0,units=0;
    bool applied=false;
    uint32_t flags=0;
    float measuredSpeed=-1;
    float old[4]{},localOld[4]{};
    bool replacedLocal=false;
    uint64_t simulation=0;
    float curve=0,entrySpeed=0;
    void walking(const WalkingSample& w,uintptr_t hero,uint64_t epoch){
        if(!hero || w.actor!=hero || !epoch || w.rig!=epoch)return;
        curve=w.top;
        if(uint32_t(tick-w.tick)<1440u && std::isfinite(w.vx) && std::isfinite(w.vy))
            entrySpeed=std::max(0.f,w.vx*std::cos(angle)+w.vy*std::sin(angle));
    }
    // A mode-16 reaction is not a walking animation. Replace its planar
    // travel with one constrained world-space walk, preserving the Z axis,
    // rotational animation, terrain test and native actor collision.
    void follow(State& s,const float* delta,const float* velocity){
        const float u=units;
        const float top=curve>=2.f*u && curve<=6.f*u?curve:4.2f*u;
        const float cx=std::cos(angle),cy=std::sin(angle);
        const bool continuing=s.last==parry && simulation && simulation==s.simulation+1;
        float base=continuing?s.pace:(s.last==parry?0.f:entrySpeed);
        if(continuing && s.expected>0.f){
            const float forward=(x-s.previousX)*std::cos(s.heading)+(y-s.previousY)*std::sin(s.heading);
            decision.forward=forward*s.pace/(s.expected*u);
            // A stopped or delayed world pose cannot latch a ban on movement.
            // Restart gently through normal collision. No stored travel debt.
            if(forward<s.expected*.1f)base=0.f;
            else base*=std::max(0.f,std::cos(angle-s.heading));
        }
        float desired=top*amount;
        const float pace=std::min(desired,std::max(0.f,base)+4.f*top*dt);
        if(!(pace>0 && std::isfinite(pace)))return;
        float cancel[4];
        // The current executable combines root+local XY before rotating
        // (6A1BA1/6), then adds world XY at 6A1D29/38. Neutralize only
        // those two local axes in the borrowed request. No actor writes.
        for(unsigned i=0;i<2;++i){
            const float* root=i?velocity:delta;
            std::memcpy(localOld+i*2,request+0x20+0x20*i,8);
            std::memcpy(old+i*2,request+0x60+0x20*i,8);
            const float bound=(std::hypot(root[0]+localOld[i*2],root[1]+localOld[i*2+1])+
                               std::hypot(old[i*2],old[i*2+1]))/((i?1.f:dt)*u);
            if(!(bound<9.f)){decision.reason="non-walk travel";return;}
            decision.proposed=std::max(decision.proposed,bound);
            cancel[i*2]=-root[0];cancel[i*2+1]=-root[1];
        }
        const float v[2]={pace*cx,pace*cy},d[2]={v[0]*dt,v[1]*dt};
        std::memcpy(request+0x20,cancel,8);std::memcpy(request+0x40,cancel+2,8);
        std::memcpy(request+0x60,d,8);std::memcpy(request+0x80,v,8);
        s.last=parry;s.tick=tick;s.simulation=simulation;s.suppliedAt=now;
        s.previousX=x;s.previousY=y;s.heading=angle;s.pace=pace;s.expected=pace*dt;
        replacedLocal=applied=true;decision.command=pace/u;decision.reason="walking";
    }
    bool stillOwns(uint64_t accepted,int mode,uintptr_t current,uint64_t id,
                   uint64_t began,uint64_t ended)const{
        return parry && parry==accepted && mode==16 && actionPtr && actionPtr==current &&
               id==recovery && launched && launched==began && !ended;
    }
    void supply(State &s,const float* delta,const float* velocity) {
        if(applied)return;
        if(s.walk==parry && (s.walkTick==tick || (simulation && s.walkSimulation==simulation))){decision.reason="native walk owner";return;}
        if(s.last==parry && (s.tick==tick || (simulation && s.simulation==simulation))){decision.reason="already supplied this tick";return;}
        decision.dt=dt;decision.reason="invalid root input";
        if(!request || !delta || !velocity || !parry || !(dt>0 && dt<=.05f) ||
           !(amount>.05f && amount<=1.001f) || !(units>0 && std::isfinite(units)) ||
           !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(angle))return;
        if(flags==observedPacket){follow(s,delta,velocity);return;}
        if(delta[0]!=0 || delta[1]!=0 || velocity[0]!=0 || velocity[1]!=0 || requestMoving(request)){
            decision.reason="legacy packet already moving";return;
        }
        // Other variants (only after a presented draw) have proved zero
        // native XY travel here. They use the same constrained gait, not a
        // separate per-frame distance cap or a latched blocked direction.
        follow(s,delta,velocity);
    }
    ~Step(){
        if(replacedLocal){std::memcpy(request+0x20,localOld,8);std::memcpy(request+0x40,localOld+2,8);}
        if(applied){std::memcpy(request+0x60,old,8);std::memcpy(request+0x80,old+2,8);}
    }
};
} // namespace parry_recovery_walk
