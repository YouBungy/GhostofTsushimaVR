#pragma once
#include "training_contact.h"
#include <algorithm>
#include <cmath>

namespace training_impact {
// Budget only travel the native strike actually asked for. Distance is in
// metres so different simulation rates and world-unit scales share one limit.
struct Approach {
    training_thrust::Context owner{};
    uint64_t stroke=0, serial=0;
    uint32_t tick=0;
    bool sampled=false;
    float travelled=0;
    float scale(training_thrust::Context actor,uint64_t physical,uint64_t input,
                uint64_t began,uint64_t now,uint32_t gameTick,float forward,float sideways,
                float unitsPerMetre) {
        if(!actor.training || !physical || !input || !began || now<began || now-began>100 ||
           !std::isfinite(forward) || !std::isfinite(sideways) || !(forward>0) ||
           !std::isfinite(unitsPerMetre) || !(unitsPerMetre>0))return 0;
        if(!training_contact::same(actor,owner) || stroke!=physical){
            owner=actor;stroke=physical;serial=input;sampled=false;travelled=0;
        }
        if(serial!=input || (sampled && tick==gameTick))return 0;
        const float step=std::hypot(forward,sideways)/unitsPerMetre;
        const float remaining=std::max(0.f,0.10f-travelled);
        if(!std::isfinite(step) || !(step>0) || remaining<=0)return 0;
        const float kept=std::min(step,remaining);
        tick=gameTick;sampled=true;travelled+=kept;
        return kept/step;
    }
};
}
