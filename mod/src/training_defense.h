#pragma once
#include "combat_policy.h"
#include "melee.h"
#include <initializer_list>
namespace training_defense {
using Time=uint64_t;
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
