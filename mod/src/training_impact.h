#pragma once
#include "training_contact.h"
#include <cmath>
#include <limits>
#include <initializer_list>
#include <cstring>

namespace training_impact {
using Context=training_thrust::Context;
// The action movement request adds local offset/velocity, then world
// offset/velocity after reading the animation. Only those four input pairs
// are borrowed. The native solver can still write its normal output fields.
class RecoveryMovement {
    unsigned char* request;
    static constexpr unsigned fields[4]={0x20,0x40,0x60,0x80};
    unsigned char saved[4][2*sizeof(float)]{};
public:
    explicit RecoveryMovement(unsigned char* input,bool suppress=true):request(suppress?input:nullptr){
        if(!request)return;
        for(unsigned i=0;i<4;++i){
            std::memcpy(saved[i],request+fields[i],sizeof saved[i]);
            std::memset(request+fields[i],0,sizeof saved[i]);
        }
    }
    void walk(float vx,float vy,float dt){
        if(!request)return;
        const float distance[2]={vx*dt,vy*dt},speed[2]={vx,vy};
        std::memcpy(request+0x60,distance,sizeof distance);
        std::memcpy(request+0x80,speed,sizeof speed);
    }
    ~RecoveryMovement(){
        if(!request)return;
        for(unsigned i=0;i<4;++i)std::memcpy(request+fields[i],saved[i],sizeof saved[i]);
    }
    RecoveryMovement(const RecoveryMovement&)=delete;
    RecoveryMovement& operator=(const RecoveryMovement&)=delete;
};
// Multiple submitters can reach the same native simulation tick. Credit a
// nonzero native walk once, including across the transition into an attack.
struct WalkTick {
    uintptr_t actor=0;
    uint64_t epoch=0;
    uint32_t tick=0;
    bool moved=false;
    bool observe(uintptr_t hero,uint64_t rig,uint32_t clock,const unsigned char* request){
        if(actor!=hero||epoch!=rig||tick!=clock){actor=hero;epoch=rig;tick=clock;moved=false;}
        for(const unsigned offset:{0x20u,0x40u,0x60u,0x80u}){
            float xy[2];std::memcpy(xy,request+offset,sizeof xy);
            if(xy[0]!=0||xy[1]!=0){const bool first=!moved;moved=true;return first;}
        }
        return true;
    }
};

// Freeze the animation's vertical contribution at the previous tick. The
// caller adds the current floor, calibrated eye offset and tracked HMD later.
inline float sampledEyeHeight(bool ownAttack,bool havePrevious,float previous,float native) {
    return ownAttack&&havePrevious&&std::isfinite(previous)?previous:native;
}
struct Time { int clip=-1; float position=0; };
struct Plan {
    Context owner{};
    uint64_t serial=0;
    uintptr_t combat=0,target=0,result=0;
    int code=-1;uintptr_t weapon=0;
};
// The player chooser's Contact call can set an already-permitted damage or
// defense result. It then returns that object without invoking its own fallback
// setter. These three native return offsets are identical in both retail images.
inline bool contactDecisionWriter(uintptr_t caller,uintptr_t contactEntry){
    if(caller<contactEntry)return false;
    const auto offset=caller-contactEntry;
    return offset==0x54b||offset==0x55e||offset==0x595;
}
// The native player chooser may offer two results; its cached path can return
// the exact same object and value as a previous attack without writing either.
// Retain only actual returned choices. The per-tick driver must also prove
// which one is currently on this weapon and matches the physical target.
struct Choices {
    Plan slots[2]{}; unsigned count=0; bool ambiguous=false;
    void put(const Plan&p){
        if(!p.serial||!p.combat||!p.target||!p.result||p.code<0||p.code>11)return;
        if(count&&(slots[0].serial!=p.serial||!training_contact::same(slots[0].owner,p.owner)))*this={};
        for(unsigned i=0;i<count;++i){
            auto &slot=slots[i];
            if(slot.result==p.result&&slot.target!=p.target){ambiguous=true;return;}
            if(slot.result==p.result&&slot.target==p.target){slot=p;return;}
        }
        if(count<2)slots[count++]=p;else ambiguous=true;
    }
    Plan current(const Plan&direct,uint64_t serial,uintptr_t combat,uintptr_t target,uintptr_t result)const{
        if(direct.serial==serial&&direct.combat==combat&&direct.target==target&&direct.result==result)return direct;
        if(!ambiguous)for(unsigned i=0;i<count;++i){
            const auto&p=slots[i];
            if(p.serial==serial&&p.combat==combat&&p.target==target&&p.result==result)return p;
        }
        return {};
    }
    // The player evaluator consumes the choice and the equipped weapon's live
    // result as two distinct native arguments. The actor's active result can
    // therefore change to an agreed positive outcome on a different object.
    // Require a fresh change on that same live weapon and same actor, plus an
    // independently observed native decision for this serial; ambiguity,
    // a recorded defensive candidate or unchanged old damage cannot grant it.
    template<class Live> Plan selected(const Plan&direct,uint64_t seq,uintptr_t combat,
                                       const Live&before,const Live&currentPlan,bool finalized)const{
        Plan exact=current(direct,seq,combat,currentPlan.target,currentPlan.result);
        if(exact.serial)return exact;
        if(ambiguous||!finalized||!before.valid||!currentPlan.valid||
           before.interaction!=currentPlan.interaction||before.target!=currentPlan.target||
           (before.result==currentPlan.result&&before.code==currentPlan.code)||
           (currentPlan.code!=0&&currentPlan.code!=1))return {};
        Plan witness{};
        auto agrees=[&](const Plan&p){
            if(p.serial!=seq||p.combat!=combat||p.weapon!=currentPlan.interaction||p.target!=currentPlan.target)return true;
            if(!p.result||p.code!=currentPlan.code)return false;
            witness=p;return true;
        };
        if(!agrees(direct))return {};
        for(unsigned i=0;i<count;++i)if(!agrees(slots[i]))return {};
        if(witness.serial)witness.result=currentPlan.result;
        return witness;
    }
    bool has(uint64_t seq,uintptr_t combat)const{
        if(!ambiguous)for(unsigned i=0;i<count;++i)if(slots[i].serial==seq&&slots[i].combat==combat)return true;
        return false;
    }
};
// Actual initiating actions on all 29 native hit records from the completed
// wooden-sword lesson, plus the two single-launch native light receipts from
// the 4 December headset fight. The common mixer cannot identify an attack.
inline int kindOf(uint64_t id){
    switch(id){
    case 0x9600081c3d3b541cULL:case 0x9600081c3d3b541dULL:
    case 0x9600081c3d3b541eULL:case 0x2e0333242868487fULL:
    case 0x2e0333242868487dULL:case 0x2e0333242868487eULL:
    case 0x27432d44357b5e45ULL:case 0x27432d44357b5e43ULL:case 0x27432d28faff582cULL:case 0xc4a74995d2f9cd89ULL:return 0;
    case 0x9600081c23bec5caULL:case 0x2e03331a45cb50caULL:case 0x2743295db4be27caULL:return 1;
    case training_thrust::piercingAction:return 2;
    default:return -1;
    }
}
inline bool authorizes(const Plan&p,const training_contact::Gate&g,Context live,
                       uint64_t serial,uint64_t typedSerial,uint64_t now,
                       uintptr_t combat,uintptr_t target,uintptr_t result,int currentCode){
    return (p.code==0||p.code==1)&&p.code==currentCode&&p.serial&&p.serial==serial&&
        typedSerial==serial&&training_contact::same(p.owner,live)&&training_contact::same(g.owner,live)&&
        g.serial==serial&&g.stroke&&g.at&&now>=g.at&&now-g.at<=1200&&!g.consumed&&
        combat&&p.combat==combat&&target&&p.target==target&&g.target==target&&result&&p.result==result;
}
// Native attack time is a pair. The driver orders the clip first, then
// compares the phase within that clip. The six 0xb0 entries at action+0x840
// end at the action's own count at +0xc60 in both retail versions.
inline bool dueAtContact(int state,Time current,Time marker,int clipCount=0){
    if(state<1||state>3||current.clip<0||marker.clip<current.clip||
       !std::isfinite(current.position)||!std::isfinite(marker.position)||
       current.position<0||marker.position<0)return false;
    if(current.clip==marker.clip)return marker.position>current.position;
    return clipCount>0&&clipCount<=6&&marker.clip<clipCount;
}
inline bool sameTime(Time a,Time b){return a.clip==b.clip&&a.position==b.position;}
}
