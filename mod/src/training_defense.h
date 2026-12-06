#pragma once
#include "combat_policy.h"
#include "parry.h"
#include <initializer_list>
namespace training_defense {
using Time=uint64_t;
struct Steel {
    melee::V3 grip, tip;
};
struct Crossing {
    float squaredDistance, degrees;
    Time age=0;
};
// Evaluate both moving segments at the same instant. Testing the player's
// previous sword against only Shimura's newest sword can miss a true crossing.
struct WeaponSweep {
    Steel player{}, opponent{};
    Time time=0, occurrence=0, rig=0;
    uint32_t scene=0, slotGeneration=0, tracking=0;

    Crossing sample(Steel held, Steel incoming, Time now, Time attack, Time owner,
                    uint32_t environment, uint32_t generation, uint32_t trackingGeneration, float radius,
                    float minimumDegrees=0.f) {
        const bool continuous=time && now>time && now-time<=100 && attack && occurrence==attack &&
            owner==rig && scene==environment && slotGeneration==generation && tracking==trackingGeneration;
        const Steel fromPlayer=continuous?player:held, fromOpponent=continuous?opponent:incoming;
        const auto dg=melee::sub(held.grip,fromPlayer.grip), dt=melee::sub(held.tip,fromPlayer.tip);
        const auto eg=melee::sub(incoming.grip,fromOpponent.grip), et=melee::sub(incoming.tip,fromOpponent.tip);
        const Time interval=continuous?now-time:0;
        player=held;opponent=incoming;time=now;occurrence=attack;rig=owner;scene=environment;slotGeneration=generation;tracking=trackingGeneration;
        const float travel=fmaxf(melee::len(dg),melee::len(dt))+fmaxf(melee::len(eg),melee::len(et));
        Crossing best{1.e18f,0.f}, qualified=best;
        if (!(radius>0.f) || !std::isfinite(travel) || !std::isfinite(radius))return best;
        const int steps=int(fminf(32.f,fmaxf(1.f,ceilf(travel/(.5f*radius)))));
        for(int k=continuous?0:steps;k<=steps;++k){
            const float f=float(k)/steps;
            const auto g=melee::add(fromPlayer.grip,melee::mul(dg,f)), t=melee::add(fromPlayer.tip,melee::mul(dt,f));
            const auto a=melee::add(fromOpponent.grip,melee::mul(eg,f)), b=melee::add(fromOpponent.tip,melee::mul(et,f));
            float s,u;const float d=melee::segSeg(g,t,a,b,s,u);
            if(d<best.squaredDistance || (d<radius*radius && d<qualified.squaredDistance)){
                const auto ours=melee::sub(t,g),theirs=melee::sub(b,a);
                const float norm=melee::len(ours)*melee::len(theirs);
                if(norm>.001f){
                    const Crossing c{d,acosf(fminf(1.f,fabsf(melee::dot(ours,theirs))/norm))*57.2957795f,
                                     interval*Time(steps-k)/Time(steps)};
                    if(d<best.squaredDistance)best=c;
                    if(d<radius*radius && d<qualified.squaredDistance && c.degrees>=minimumDegrees)qualified=c;
                }
            }
        }
        // Near-parallel steel can be closest just before a valid crossing.
        return qualified.squaredDistance<radius*radius ? qualified : best;
    }
};
inline bool outgoingStroke(Time incoming,Time handBegan,Time strokeBegan,Time recognized,Time now,Time window) {
    return incoming&&handBegan&&handBegan<incoming&&strokeBegan&&strokeBegan<incoming&&
        recognized>=strokeBegan&&now>=recognized&&now-recognized<=window;
}
// Keep the time of a measured intercept when the game asks again after the
// hand has slowed. The same movement cannot refresh or transfer this contact.
struct Intercept {
    uintptr_t actor=0;
    Time attack=0,rig=0,hand=0,at=0;
    uint32_t scene=0,tracking=0;
    void note(uintptr_t target,Time incoming,Time owner,uint32_t environment,uint32_t generation,
              Time motion,Time contact,Time lead) {
        if(!target||!incoming||!motion||contact<incoming||contact<motion||contact-motion>lead)return;
        if(actor==target&&attack==incoming&&rig==owner&&scene==environment&&tracking==generation&&
           hand==motion&&at)return;
        *this={target,incoming,owner,motion,contact,environment,generation};
    }
    Time atFor(uintptr_t target,Time incoming,Time owner,uint32_t environment,uint32_t generation,
               Time currentMotion,Time now,Time lifetime) const {
        return target && actor==target && attack==incoming && rig==owner && scene==environment &&
               tracking==generation && (!currentMotion||currentMotion==hand) && at && now>=at &&
               now-at<lifetime ? at : 0;
    }
};
struct LineWitness { bool held=false,entered=false; };
// The backup line is between the two bodies. A cut travelling along it can stay
// inside throughout. Only a new crossing during this movement can deflect it.
inline LineWitness lineWitness(const parry::Hist &h,Time sampleNow,Time now,Time incoming,Time movement,
                               melee::V3 attacker,melee::V3 landing,const parry::Cfg &cfg) {
    LineWitness result;
    if(!h.n || !incoming || incoming>now || !(cfg.tolCm>0.f))return result;
    const float window=cfg.windowMs*cfg.windowMult,tolerance2=cfg.tolCm*cfg.tolCm;
    if(!(window>=0.f))return result;
    auto inside=[&](int i) {float a,b;return melee::segSeg(h.g[i],h.t[i],attacker,landing,a,b)<=tolerance2;};
    const int latest=h.idx(0);
    if(h.ms[latest]>sampleNow || sampleNow-h.ms[latest]>100)return result;
    result.held=inside(latest);
    if(!movement || movement>now)return result;
    const Time age=now-(incoming>movement?incoming:movement);
    for(int k=0;k+1<h.n;++k){
        const int i=h.idx(k),j=h.idx(k+1);
        if(h.ms[i]>sampleNow || sampleNow-h.ms[i]>age || float(sampleNow-h.ms[i])>window)break;
        if(h.ms[j]>=h.ms[i] || h.ms[i]-h.ms[j]>100)break;
        if(inside(i)&&!inside(j)){result.entered=true;break;}
    }
    return result;
}
// Native outcome queries keep their own identity/last-query clock. This clock
// measures only accepted-defense safety and observed physical overlap.
struct Clock {
    Time began=0,first=0,last=0,impactAt=0;
    void note(Time now,bool same,bool newPerfect,Time physicalAt) {
        if(!same || !began || now<began){began=first=last=now;impactAt=0;}
        if(newPerfect){first=now;if(last<now)last=now;}
        if(physicalAt>=first && physicalAt<=now && physicalAt>last)last=physicalAt;
    }
    void impact(Time at,Time eventFirst) {
        if(!began || began!=eventFirst || impactAt || at<began)return;
        impactAt=at;if(first<at)first=at;if(last<at)last=at;
    }
    bool blocks(Time now,int outcome,Time swingBegan,Time swingRecognized,
                Time ordinaryMs,Time perfectMs,bool impactPolicy) const {
        return combat_policy::defendedTouch(now,first,last,
            impactPolicy&&outcome==10?9:outcome,swingBegan,swingRecognized,ordinaryMs,perfectMs);
    }
};
inline Time overlap(Time now,Time sample,const melee::V3 &a,const melee::V3 &b,
                    const melee::V3 &c,const melee::V3 &d,float unitsPerMeter,
                    float distanceCm,float crossDegrees) {
    if(!sample || now<sample || now-sample>100 || !std::isfinite(unitsPerMeter) ||
       unitsPerMeter<=0 || !std::isfinite(distanceCm) || distanceCm<=0 ||
       !std::isfinite(crossDegrees) || crossDegrees<0 || crossDegrees>90)return 0;
    for(const auto &v:{a,b,c,d})if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z))return 0;
    const auto u=melee::sub(b,a),v=melee::sub(d,c);const float lu=melee::len(u),lv=melee::len(v);
    if(!(lu>1e-3f&&lv>1e-3f))return 0;
    const float angle=acosf(fminf(1.f,fabsf(melee::dot(u,v)/(lu*lv))))*57.2957795f;
    float s=0,t=0;const float square=melee::segSeg(a,b,c,d,s,t);
    const float limit=distanceCm*unitsPerMeter*.01f;
    return std::isfinite(square)&&square<=limit*limit&&angle>=crossDegrees?sample:0;
}
}
