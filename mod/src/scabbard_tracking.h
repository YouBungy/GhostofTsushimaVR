#pragma once
#include <algorithm>
#include "avatar_rig.h"
#include "stab.h"

namespace scabbard_tracking {
template<class Pose> bool valid(const Pose& measured){
    float norm=0;
    for(float q:measured.q)norm+=q*q;
    return norm>.98f&&norm<1.02f&&std::isfinite(measured.p[0]+measured.p[1]+measured.p[2]);
}
// A held object and its wrist consume one LOCAL pose. When tracking disappears,
// retain that pose in the room so ordinary game locomotion can still be composed
// and swept. Only the visual pose is recovered here. Input ownership stays raw.
template<class Pose> struct Grip {
    Pose shown{};
    avatar_rig::Owner owner{};
    uint32_t epoch=0,origin=0,recenter=0;
    int64_t time=0;
    bool have=false,recovering=false,tracked=false;

    bool sameSpace(const avatar_rig::Owner& rig,uint32_t scene,uint32_t space,uint32_t center)const{
        return owner.matches(rig)&&epoch==scene&&origin==space&&recenter==center;
    }
    bool step(bool carrying,const avatar_rig::Owner& rig,uint32_t scene,uint32_t space,uint32_t center,
              int64_t stamp,const Pose* measured,Pose& out){
        if(!rig.valid()){*this={};return false;}
        if(stamp<=0){
            // A missing head packet cannot supply a new reference-space ID.
            // Retain the old LOCAL grip for recovery when a real packet returns.
            if(carrying&&owner.matches(rig)&&epoch==scene&&recenter==center){tracked=false;recovering=have;}
            else *this={};
            return false;
        }
        if(!sameSpace(rig,scene,space,center)||stamp<time){
            *this={};owner=rig;epoch=scene;origin=space;recenter=center;
        }
        const auto delta=stamp-time;
        if(carrying&&have&&delta>100000000)recovering=true;
        time=stamp;
        if(measured&&!valid(*measured))measured=nullptr;
        tracked=measured!=nullptr;
        if(!measured){
            if(!carrying){have=false;return false;}
            if(!have)return false;
            recovering=true;out=shown;return true;
        }
        if(carrying&&have&&recovering){
            float d[3];
            for(int i=0;i<3;++i)d[i]=measured->p[i]-shown.p[i];
            const float distance=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
            const float angle=stab::qangle(shown.q,measured->q);
            const float dt=std::min(.025f,float(delta)*1e-9f);
            // Limit the discontinuity only while the controller is returning.
            // Passing the same OpenXR sample to both eyes cannot spend this twice.
            const float t=std::min({1.f,3.5f*dt/std::max(.00001f,distance),10.f*dt/std::max(.00001f,angle)});
            if(t<1.f && (distance>.001f||angle>.003f)){
                for(int i=0;i<3;++i)shown.p[i]+=d[i]*t;
                float q[4];stab::qslerp(shown.q,measured->q,t,q);std::memcpy(shown.q,q,sizeof q);
                out=shown;return true;
            }
        }
        shown=*measured;out=shown;have=true;recovering=false;return true;
    }
};
// Both the early camera and its late fallback publish the same held left
// hand. Their ordinary arm filters are local to different call sites.
template<class Pose> struct CarryInput {
    Grip<Pose> visual;
    stab::Sampled filter;
    uint64_t filterSerial=0,blendTime=0;
    float blend=0;

    void weight(bool held,bool visible,uint64_t now,float dt,float& ordinary){
        if(held){
            const float elapsed=blendTime&&now>=blendTime?std::min(.1f,float(now-blendTime)*.001f):dt;
            ordinary=std::clamp(blend+(visible?elapsed:-elapsed)/.25f,0.f,1.f);
        }
        blend=ordinary;blendTime=now;
    }
};
}
