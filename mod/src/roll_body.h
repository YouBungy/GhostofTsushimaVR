#pragma once
#include <cmath>
#include <cstdint>

namespace roll_body {
// Native gameplay and camera height remain independent. This policy only picks
// a previously observed normal render pose, before the usual VR arm solve.
enum class Motion { Normal, Dodge, Roll, Recovery, Other };
struct State {
    uintptr_t owner=0;uint32_t epoch=0,frame=0;int count=0;
    bool haveFrame=false,havePose=false;float weight=0;
    struct Step {bool capture=false;float weight=0;};
    Step step(uintptr_t node,uint32_t generation,uint32_t tick,int joints,float dt,
              Motion motion,bool enabled,bool fresh) {
        if(owner!=node || epoch!=generation || count!=joints) {
            *this={};owner=node;epoch=generation;count=joints;
        }
        if(!enabled || !node || joints<=0 || motion==Motion::Other) {weight=0;havePose=false;return {};}
        const bool newTick=!haveFrame || frame!=tick;
        if(newTick && haveFrame && uint32_t(tick-frame)>8u) {weight=0;havePose=false;}
        haveFrame=true;frame=tick;
        if(!fresh)return {};
        // The first dodge precedes a double-press roll. Preserve the standing
        // snapshot without changing that ordinary dodge's drawn animation.
        if(motion==Motion::Dodge) {weight=0;return {};}
        if(motion==Motion::Roll && havePose)weight=1;
        else if(motion==Motion::Normal && newTick && weight>0 && std::isfinite(dt) && dt>0) {
            weight=std::fmax(0.f,weight-std::fmin(dt,.1f)/.15f);
        }
        // Recovery never starts a hold, but keeps an existing roll hold until
        // normal locomotion resumes. Repeated jobs cannot accelerate release.
        if(motion==Motion::Normal && weight==0) {havePose=true;return {true,0};}
        return {false,havePose?weight:0};
    }
};
}
