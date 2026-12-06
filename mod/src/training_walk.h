#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace training_walk {
// Controller intent, not an artificial position. Let the original walk solver
// handle turns, braking, gravity and collision whenever it supplies the step.
struct Intent { bool valid=false; float amount=0,angle=0; };
constexpr float walkFraction=.75f;
inline Intent choose(bool freshStick,float amount,float degrees,bool validHeading,
                     bool freshNative,float nativeAmount,float nativeAngle) {
    if(!freshStick || !std::isfinite(amount) || amount<0 || amount>1.001f)return {};
    if(amount<.001f)return {true,0,0};
    const bool constrained=freshNative&&std::isfinite(nativeAmount)&&nativeAmount>.001f&&
        nativeAmount<=1.001f&&std::isfinite(nativeAngle);
    if(!constrained && (!validHeading||!std::isfinite(degrees)))return {};
    return {true,walkFraction*std::min(amount,constrained?nativeAmount:amount),
        constrained?nativeAngle:degrees*.017453292519943295f};
}
// A local animation step and the world walk are added by the game. Keep the
// player's direction and let a faster opening replace the slowed walk up to
// its unslowed speed. No input, braking, strafing or reversing gets a boost.
struct Opening {
    float vx=0,vy=0,dt=0,maxGain=1.f;
    bool prepare(Intent in,float stickDegrees,float actorDegrees,float x,float y,float seconds,float top){
        if(!in.valid || !(in.amount>0.f) || !(seconds>0.f && seconds<=.1f) || !(top>0.f && std::isfinite(top)))return false;
        const float facing=actorDegrees*.017453292519943295f;
        const float speed=std::hypot(x,y);
        constexpr float forward=.70710678f;
        if(!(speed>0 && std::isfinite(speed) &&
             std::cos(stickDegrees*.017453292519943295f-facing)>forward &&
             std::cos(in.angle-facing)>forward &&
             x*std::cos(facing)+y*std::sin(facing)>forward*speed))return false;
        maxGain=std::min(1.f,in.amount*top/speed)/walkFraction;
        if(!(maxGain>1.f))return false;
        vx=x;vy=y;dt=seconds;return true;
    }
    float gain(float forwardTravel) const {
        const float distance=std::hypot(vx,vy)*dt;
        if(!(distance>0.f && forwardTravel>distance && std::isfinite(forwardTravel)))return 1.f;
        return std::min(maxGain,forwardTravel/distance);
    }
};
// A mode-16 action can be the only movement submitter on a tick. Start with
// Jin's last walking velocity and use a bounded acceleration only over that gap.
// Both submitters use the same game clock and the native world-space solver.
struct Gait {
    uintptr_t hero=0;uint64_t epoch=0;
    uint32_t tick=0;bool claimed=false,haveTick=false;
    bool keptNative=false,previousNative=false,practiceClaim=false;
    uint32_t positionTick=0;bool havePosition=false,haveAccepted=false;
    float lastX=0,lastY=0,acceptedSpeed=0;
    float vx=0,vy=0,top=0;
    uint32_t sampledTick=0;bool sampled=false;float gaitX=0,gaitY=0;
    void sample(uint32_t t,float x,float y,float units){
        sampled=nativeVelocity(x,y,units);sampledTick=t;gaitX=x;gaitY=y;
    }
    void bind(uintptr_t h,uint64_t e) {
        if(hero!=h||epoch!=e){*this={};hero=h;epoch=e;}
    }
    void begin(uint32_t t){
        if(!haveTick||tick!=t){
            previousNative=keptNative;keptNative=false;
            tick=t;claimed=practiceClaim=false;haveTick=true;
        }
    }
    bool nativeVelocity(float x,float y,float units) const {
        return units>0 && std::isfinite(x)&&std::isfinite(y)&&std::hypot(x,y)<9.f*units;
    }
    // The actor transform records actual travel through the previous physics
    // tick, including a wall stopping an otherwise positive walking request.
    void position(uint32_t t,float x,float y,float units){
        if(havePosition && positionTick==t)return;
        const float seconds=float(t-positionTick)/1440.f;
        haveAccepted=havePosition && std::isfinite(x) && std::isfinite(y) &&
            seconds>0.f && seconds<=.1f;
        if(haveAccepted){
            acceptedSpeed=std::hypot(x-lastX,y-lastY)/seconds;
            haveAccepted=std::isfinite(acceptedSpeed) && acceptedSpeed<9.f*units;
        }
        havePosition=std::isfinite(x)&&std::isfinite(y);
        lastX=x;lastY=y;positionTick=t;
    }
    void limitToAccepted(){
        const float speed=std::hypot(vx,vy);
        if(haveAccepted && speed>acceptedSpeed && speed>0.f){
            const float fraction=acceptedSpeed/speed;
            vx*=fraction;vy*=fraction;
        }
    }
    void forgetSpeed(){vx=vy=0;sampled=false;}
    void observe(float x,float y,float curveHigh,float units){
        if(nativeVelocity(x,y,units)){vx=x;vy=y;}
        if(std::isfinite(curveHigh)&&curveHigh>=2.f*units&&curveHigh<8.f*units)top=curveHigh;
    }
    bool useGait(Intent intent){
        if(!sampled||sampledTick!=tick||!intent.valid)return false;
        const float s=std::hypot(gaitX,gaitY);
        // A stationary native descriptor cannot freeze a newly held stick.
        // A neutral stick can, however, legitimately retain braking velocity.
        if(s<.01f&&intent.amount>0.f)return false;
        // The retained descriptor can repeat its last moving sample. At
        // neutral only accept genuine deceleration, otherwise gap() brakes.
        if(intent.amount==0.f && s>0.f &&
           (s>=std::hypot(vx,vy) || gaitX*vx+gaitY*vy<=0.f))return false;
        vx=gaitX;vy=gaitY;return true;
    }
    void gap(Intent intent,float dt,float units){
        if(!intent.valid||!(dt>0.f)||dt>.1f||!(units>0))return;
        const float cap=top>0?top:4.2f*units;
        const float speed=cap*intent.amount;
        const float dx=std::cos(intent.angle)*speed-vx,dy=std::sin(intent.angle)*speed-vy;
        const float difference=std::hypot(dx,dy);
        if(difference>0){
            const float maxChange=cap*(speed<std::hypot(vx,vy)?6.f:4.f)*dt;
            const float fraction=std::min(1.f,maxChange/difference);
            vx+=dx*fraction;vy+=dy*fraction;
        }
    }
};
}
