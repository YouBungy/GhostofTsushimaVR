#pragma once
#include "attack.h"

// Gesture classification only. Native attack delivery must use a separately
// verified thrust record, never relabel a saved slash. Inputs are coherent,
// player-relative cm; axis is the calibrated blade's forward direction in the
// SAME coordinates, not controller aim or the previous rendered sword.
namespace heavy_thrust {
// Current calibrated blade orientation, expressed in the same right/forward/up
// axes as relativeGrip. Only orientation comes from this tick's held geometry;
// displacement/speed NEVER use world-space tip positions or animation history.
inline atk::V3 relativeAxis(atk::V3 direction,const float *basis) {
    const atk::V3 x={-basis[4],-basis[5],-basis[6]},y={basis[0],basis[1],basis[2]},z={basis[8],basis[9],basis[10]};
    const float xx=atk::dot(x,x),yy=atk::dot(y,y),zz=atk::dot(z,z);
    if(!(xx>1e-6f && yy>1e-6f && zz>1e-6f))return {};
    return {atk::dot(direction,x)/xx,atk::dot(direction,y)/yy,atk::dot(direction,z)/zz};
}
struct Config {
    float travelCm=14, speedMps=1.8f, alignment=.85f, rearmMps=.8f;
    uint64_t windowMs=150, gapMs=100;
};
struct Sample { atk::V3 grip,axis; uint64_t time=0; };
struct Result { bool thrust=false; float travelCm=0,speedMps=0,alignment=0; };
struct Detector {
    Sample history[32]{}; int count=0; bool armed=true; uint64_t motionAt=0;
    void reset(){Detector fresh;*this=fresh;}
    Result step(uint64_t now,atk::V3 grip,atk::V3 axis,bool allowed,bool charged,
                const Config &c={}) {
        Result r{};
        const float axisLength=atk::len(axis);
        if(!allowed || !std::isfinite(grip.x+grip.y+grip.z+axisLength) || axisLength<.001f) {
            reset();return r;
        }
        axis=atk::mul(axis,1/axisLength);
        if(count && now==history[count-1].time)return r; // repeated sample is not new motion
        if(count && (now<history[count-1].time || now-history[count-1].time>c.gapMs))reset();
        if(count) {
            const auto &last=history[count-1];
            const float speed=atk::len(atk::sub(grip,last.grip))*10/float(now-last.time);
            if(speed<c.rearmMps)motionAt=0;
            else if(!motionAt)motionAt=last.time;
            if(!armed && speed<c.rearmMps){armed=true;count=0;}
        }
        if(count==32){for(int i=1;i<count;i++)history[i-1]=history[i];--count;}
        history[count++]={grip,axis,now};
        int first=count-1;while(first>0 && now-history[first-1].time<=c.windowMs)--first;
        // The intent ring and this ring have different capacities. Measure the
        // charged motion from its onset in both, or a shorter tip history can
        // consume the charge as a slash before this detector recognizes the stab.
        if(charged && motionAt)while(first<count-1 && history[first].time<motionAt)++first;
        if(first==count-1)return r;
        const auto delta=atk::sub(grip,history[first].grip);
        const float distance=atk::len(delta);
        if(distance<.001f)return r;
        // Both ends must point along the travel. A sword rotating into alignment
        // at the end of a sideways slash cannot reclassify that slash as a stab.
        r.alignment=fminf(atk::dot(delta,axis),atk::dot(delta,history[first].axis))/distance;
        r.travelCm=distance*r.alignment;
        r.speedMps=r.travelCm*10/float(now-history[first].time);
        const bool stroke=r.alignment>=c.alignment && r.travelCm>=c.travelCm && r.speedMps>=c.speedMps;
        if(armed && stroke){armed=false;r.thrust=charged;}
        return r;
    }
};
}
