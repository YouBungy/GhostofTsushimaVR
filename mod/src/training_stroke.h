#pragma once
#include "attack.h"
#include "heavy_thrust.h"
#include "melee.h"
#include <cmath>
#include <cstdint>

// A tracked cut and the lift that returns the sword to guard have independent
// tip-speed peaks. Only a purposeful pass can own the wooden-sword input.
namespace training_stroke {
inline constexpr heavy_thrust::Config woodenThrust{10.f, 1.35f, .82f, .8f, 150, 100};

inline melee::Cfg contactRules(melee::Cfg rules,bool paidThrust) {
    if(paidThrust) {
        constexpr heavy_thrust::Config original{};
        rules.minSpeed *= woodenThrust.speedMps / original.speedMps;
        rules.minTravelCm *= woodenThrust.travelCm / original.travelCm;
    }
    return rules;
}

// The melee buffer keeps eight blade poses. At 144 Hz those can cover less
// than 50 ms. When the grip has already proved the full signed travel on this
// very stroke, judge the remaining target-relative travel over the observed
// time. The closing-speed, actual intersection and repeat-hit checks still run.
inline void useMeasuredPush(melee::Cfg& rules,const melee::Core& core,std::uint64_t now,
                            std::uint64_t onset,float measuredCm) {
    if(!onset || !(measuredCm>=rules.minTravelCm) || core.hn!=melee::HIST)return;
    const auto oldestAfterAppend=core.hms[1];
    if(oldestAfterAppend<=onset || oldestAfterAppend>=now)return;
    rules.minTravelCm=fminf(rules.minTravelCm,rules.minSpeed*.1f*float(now-oldestAfterAppend));
}

// A charged wooden-sword thrust starts at the push, including when the grip
// reverses from a draw-back without a stationary sample between the two.
inline heavy_thrust::Result thrust(heavy_thrust::Detector& detector, std::uint64_t now,
                                  atk::V3 grip, atk::V3 axis, bool allowed, bool charged) {
    if (allowed && detector.armed && detector.count && charged) {
        const auto& last = detector.history[detector.count - 1];
        const float axisLength = atk::len(axis);
        if (now > last.time && now - last.time <= woodenThrust.gapMs && axisLength > .001f) {
            const float axial = atk::dot(atk::sub(grip, last.grip), axis) / axisLength;
            if (axial * 10.f < -woodenThrust.rearmMps * float(now - last.time)) {
                detector.reset();
            }
        }
    }
    return detector.step(now, grip, axis, allowed, charged, woodenThrust);
}

// A fitted attachment supplies the blade's direction in the controller. Use
// that *one* direction for every real grip pose in the adult stroke window.
// Otherwise animation of the wooden socket becomes measured player motion.
struct RoomBlade {
    struct Rotation {
        float x=0,y=0,z=0,w=1;
        std::uint64_t at=0;
        float headRight=0,headForward=0;
    };
    Rotation samples[atk::HN]{};int count=0;

    static atk::V3 tip(atk::V3 grip,const Rotation& q,atk::V3 axis,float length){
        const float x=2.f*(q.y*axis.z-q.z*axis.y),y=2.f*(q.z*axis.x-q.x*axis.z),z=2.f*(q.x*axis.y-q.y*axis.x);
        const atk::V3 xr={axis.x+q.w*x+q.y*z-q.z*y,axis.y+q.w*y+q.z*x-q.x*z,axis.z+q.w*z+q.x*y-q.y*x};
        return atk::add(grip,atk::mul({xr.x,-xr.z,xr.y},length));
    }
    bool project(atk::Intent& intent,std::uint64_t now,atk::V3 grip,const float* raw,
                 const float* local,float length,atk::V3& current,const float* head=nullptr){
        const float norm=std::sqrt(raw[0]*raw[0]+raw[1]*raw[1]+raw[2]*raw[2]+raw[3]*raw[3]);
        const atk::V3 axis={local[0],local[1],local[2]};
        if(!(norm>.0001f) || !std::isfinite(norm+length+axis.x+axis.y+axis.z+grip.x+grip.y+grip.z) || !(length>0))return false;
        Rotation q={raw[0]/norm,raw[1]/norm,raw[2]/norm,raw[3]/norm,now};
        if(head){
            const float x=-2.f*(head[0]*head[2]+head[3]*head[1]);
            const float y=1.f-2.f*(head[0]*head[0]+head[1]*head[1]);
            const float lengthXY=std::hypot(x,y);
            if(lengthXY>.25f){q.headRight=x/lengthXY;q.headForward=y/lengthXY;}
        }
        if(!intent.n)count=0;
        const int first=count-intent.n;
        if(first<0)return false;
        for(int i=0;i<intent.n;++i){
            const auto& prior=samples[first+i];
            if(prior.at!=intent.tms[i])return false;
            intent.tp[i]=tip(intent.grip[i],prior,axis,length);
        }
        current=tip(grip,q,axis,length);
        if(count==atk::HN){for(int i=1;i<count;++i)samples[i-1]=samples[i];--count;}
        samples[count++]=q;
        return true;
    }
    bool rigidTurn(const atk::Intent& motion)const{
        if(motion.n<2||count<motion.n)return false;
        const int end=motion.n-1,offset=count-motion.n;
        const auto& head=samples[offset+end];
        const atk::V3 delta={motion.swDx,motion.swDy,motion.swDz};
        // Match the exact velocity window chosen by Intent, including reversals.
        for(int i=end-1;i>=0;--i){
            const auto& prior=samples[offset+i];
            if(prior.at!=motion.tms[i]||head.at!=motion.tms[end]||
               atk::len(atk::sub(atk::sub(motion.tp[end],motion.tp[i]),delta))>.025f)continue;
            if((!prior.headRight&&!prior.headForward)||(!head.headRight&&!head.headForward))return false;
            const float cs=prior.headRight*head.headRight+prior.headForward*head.headForward;
            const float sn=prior.headForward*head.headRight-prior.headRight*head.headForward;
            if(cs>.9986f)return false;
            auto rotate=[&](atk::V3 p){return atk::v3(cs*p.x+sn*p.y,cs*p.y-sn*p.x,p.z);};
            const auto startTip=motion.tp[i],startGrip=motion.grip[i];
            const float carried=atk::len(atk::sub(rotate(startTip),startTip));
            const float residual=atk::len(atk::sub(motion.tp[end],rotate(startTip)));
            const float gripResidual=atk::len(atk::sub(motion.grip[end],rotate(startGrip)));
            return carried>=6.f && residual<=fmaxf(3.f,.45f*atk::len(delta)) &&
                   gripResidual<=fmaxf(3.f,.45f*atk::len(atk::sub(motion.grip[end],startGrip)));
        }
        return false;
    }
};

inline bool attacks(float handForward, float handUp, float handSide,
                    float tipForward, float tipUp, float tipSide, bool thrust) {
    if (!std::isfinite(handForward + handUp + handSide + tipForward + tipUp + tipSide))
        return false;
    if (thrust) return true; // Already charged and classified by the physical axial thrust detector.
    const float handFlat = std::hypot(handForward, handSide);
    const float tipFlat = std::hypot(tipForward, tipSide);
    // A genuine ascending cut can still be driven at the opponent. A wrist
    // rotating the point back up, or a grip drawing straight back, cannot.
    const bool drivesForward = handForward >= 6.f && handForward >= .25f * std::hypot(handFlat, handUp);
    const bool lifts = tipUp > .65f * tipFlat && handUp > -2.f;
    const bool withdraws = handForward < -3.f && -handForward > std::fabs(handSide) &&
                           tipForward < 0.f && tipUp >= -std::fabs(tipSide);
    return drivesForward || (!lifts && !withdraws);
}

struct Pass {
    std::uint64_t stroke = 0, quietFrom = 0;
    float pointTravelCm=0;
    bool owns(std::uint64_t began)const{return began && stroke==began;}
    void interrupt(atk::Intent& motion){
        *this={};
        motion.n=0;motion.motionAt=motion.winFrom=0;motion.revCm=0;
        motion.armed=true;motion.haveDir=motion.thrustStroke=false;
    }
    void sample(std::uint64_t began, std::uint64_t moving, bool recognized,
                bool allowed, bool attack,std::uint64_t now=0,std::uint64_t rearmMs=0) {
        if(!allowed||moving||recognized)quietFrom=0;
        else if(stroke&&now){
            if(!quietFrom||now<quietFrom)quietFrom=now;
            if(now-quietFrom>=rearmMs)stroke=0;
        }
        if (!allowed || (moving && moving != stroke)) stroke = 0;
        if (recognized) stroke = attack ? began : 0;
        if(!stroke || recognized)pointTravelCm=0.f;
    }
};
}
