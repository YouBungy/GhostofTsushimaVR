#pragma once
#include <cmath>
#include <cstdint>

// Only the verified frozen targeting lesson uses this geometry. The real blade
// still drives gestures, parries, collisions and rendering. No target snapping.
// 22 Nov (owner, third headset run: "the hitbox needs to be longer" - "only for this tutorial thingy"): 400 -> 800 cm, and
// the enemies offered to the blade reach as far (the ordinary 450 cm limit would have cut the longer blade short).
namespace prologue_target_reach {
constexpr float maxLengthCm=800.f;
constexpr float candidateRangeCm=maxLengthCm+150.f;   // the blade's length plus an arm and half a body
// How far from Jin an enemy may stand and still be offered to the blade: the ordinary limit, wider only in the lesson.
inline float candidateRange(uint64_t lesson,float ordinaryCm){
    return lesson&&ordinaryCm<candidateRangeCm?candidateRangeCm:ordinaryCm;
}
inline bool extend(uint64_t lesson,bool physicalStroke,float unitsPerCm,
                   const float *guard,const float *tip,float *out){
    for(int i=0;i<3;++i)out[i]=tip[i];
    if(!lesson||!physicalStroke||!std::isfinite(unitsPerCm)||unitsPerCm<=0)return false;
    float d[3];float length2=0;
    for(int i=0;i<3;++i){if(!std::isfinite(guard[i])||!std::isfinite(tip[i]))return false;
        d[i]=tip[i]-guard[i];length2+=d[i]*d[i];}
    const float length=std::sqrt(length2),limit=maxLengthCm*unitsPerCm;
    if(!std::isfinite(length)||!std::isfinite(limit)||length<unitsPerCm||length>=limit)return false;
    for(int i=0;i<3;++i)out[i]=guard[i]+d[i]*(limit/length);
    return true;
}
// The blade the lesson's contact test uses, from the tracked guard and tip: the cutting edge only (the last cutCm before the
// tip, as in ordinary combat), stretched to the lesson length along the real blade.
inline bool lessonBlade(float unitsPerCm,float cutCm,const float *guard,const float *tip,float *outGuard,float *outTip){
    float d[3];float length2=0;
    for(int i=0;i<3;++i){if(!std::isfinite(guard[i])||!std::isfinite(tip[i]))return false;
        d[i]=guard[i]-tip[i];length2+=d[i]*d[i];outGuard[i]=guard[i];}
    const float length=std::sqrt(length2);
    if(!std::isfinite(length)||length<=0)return false;
    if(length>cutCm&&length>1.f)for(int i=0;i<3;++i)outGuard[i]=tip[i]+d[i]*(cutCm/length);
    return extend(1,true,unitsPerCm,outGuard,tip,outTip);
}
// 22 Nov, fourth headset run (owner: "I couldn't hit the last enemy"): with a blade this long the part at the enemy's distance
// jumps over a body between two samples. In the lesson the whole blade's path over the last 150 ms is tested (melee.h, sweepMs).
constexpr int sweepMs=150;
constexpr float sweepStepCm=15.f;
template<class Rules> Rules contactRules(uint64_t lesson,Rules rules){
    if(lesson){rules.sweepMs=sweepMs;rules.sweepStepCm=sweepStepCm;}
    return rules;
}
struct Boundary {
    uint64_t lesson=0;
    bool changed(uint64_t current){const bool change=current!=lesson;lesson=current;return change;}
};
}
