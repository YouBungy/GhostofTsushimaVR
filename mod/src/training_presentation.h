#pragma once
#include "training_impact.h"

namespace training_presentation {
// An owned training input and a matching native launch may precede the
// physical hit. Locomotion and mixer actions can only continue a prior hold.
inline bool standingSample(float cm){return cm>=130.f && cm<=158.f;}
inline bool locomotion(uint64_t action) {
    return action==0x0b7cb6129654475eULL || action==0x28f5605f5bf959b5ULL ||
           action==0x82c9ecb17be316f9ULL || action==0x0b7cc655658e2e2eULL;
}
inline bool recoveryBridge(uint64_t action);
// A preparation which the game actually started can deactivate walking before
// the worker sees contact. This only retains the existing training walk.
inline bool startedHeavy(const training_thrust::Tap& tap,training_thrust::Context who,
                         uint64_t now,uint64_t seq,int kind){
    return kind==1 && tap.acknowledged && tap.current(who,now,seq);
}
struct Stroke {
    training_thrust::Context owner{};
    uint64_t at=0, serial=0;
    void takeMode(training_thrust::Context who,uint64_t time,uint64_t seq){
        if(who.training && who.hero && who.epoch && time && seq)*this={who,time,seq};
    }
    void witness(training_thrust::Context who,uint64_t time,uint64_t seq,int kind,uint64_t action) {
        const bool prep=action==training_thrust::Tap::startAction || action==training_thrust::Tap::secondStartAction;
        if(who.training && time && seq && kind>=0 && kind<=2 &&
           (training_impact::kindOf(action)==kind || (kind>0 && prep)))
            *this={who,time,seq};
    }
    uint64_t active(training_thrust::Context live,uint64_t now,int mode,uint64_t action,uint64_t interrupted) const {
        if(!serial || !training_contact::same(owner,live) || now<at || now-at>3000 ||
           interrupted>=at || (mode!=1 && mode!=16))return 0;
        if(locomotion(action) || recoveryBridge(action) || training_impact::kindOf(action)>=0 ||
           action==training_thrust::Tap::startAction || action==training_thrust::Tap::secondStartAction)return serial;
        return 0;
    }
};

// These two native recovery transitions occur between the trainer's attack and
// neutral walk. They are not standing samples and cannot initiate an override.
inline bool recoveryBridge(uint64_t action) {
    return action==0x7dfa68b9558f5a2dULL || action==0x215797dedbfb2761ULL;
}
struct Shape {
    float head[3]{},hips[3]{};
    bool close(const Shape& ref,float cm) const {
        if(!(cm>0))return false;
        const float dx=hips[0]-ref.hips[0],dy=hips[1]-ref.hips[1];
        const float hx=head[0]-ref.head[0],hy=head[1]-ref.head[1];
        return dx*dx+dy*dy<100*cm*cm && hx*hx+hy*hy<144*cm*cm &&
            std::fabs(head[2]-ref.head[2])<9*cm && std::fabs(hips[2]-ref.hips[2])<9*cm;
    }
};
struct Sample { float weight=0; bool capture=false; };
struct RecoveryPose {
    uint64_t serial=0, settledAt=0;
    Shape rest{};
    bool haveRest=false, finished=false;
    float displayed[3]{};
    uint64_t displayedSerial=0;
    void rememberPelvis(uint64_t stroke,const float* pelvis){
        for(int i=0;i<3;i++)displayed[i]=pelvis[i];
        displayedSerial=stroke;
    }
    const float* copyTarget(uint64_t stroke)const{
        return stroke && displayedSerial==stroke ? displayed : rest.hips;
    }
    Sample step(uint64_t now,uint64_t stroke,int mode,bool walking,const Shape& shape,float cm) {
        if(!stroke){
            serial=settledAt=displayedSerial=0;finished=false;
            // Normal 634-joint walking/idle stood at 134-147 cm in the native recording.
            // Reject low transitional poses when entering or resuming the lesson.
            if(walking && mode==1 && cm>0 && standingSample(shape.head[2]/cm)){
                rest=shape;haveRest=true;return {0,true};
            }
            return {};
        }
        if(stroke!=serial){serial=stroke;settledAt=0;finished=false;}
        if(!haveRest || finished)return {};
        if(mode!=1 || !walking || !shape.close(rest,cm)){settledAt=0;return {1,false};}
        if(!settledAt)settledAt=now;
        const auto age=now>=settledAt?now-settledAt:0;
        if(age<=64)return {1,false};
        if(age>=160){finished=true;return {};}
        const float t=float(age-64)/96.f;
        return {1.f-t*t*(3.f-2.f*t),false};
    }
};
// Only one vertical blend. Use a recent neutral child sample even if a
// delayed action arrives after a bent frame. A new attack beginning during
// the release starts from the view actually delivered, without a second lift.
struct EyeHistory {
    uint64_t observed=0,lastTime=0,lastSerial=0;
    float eye=0,pinned=0,delivered=0;
    bool hold=false;
    float apply(uint64_t ms,uint64_t serial,bool eligible,int mode,bool walking,
                float nativeHeadCm,float proposed,float weight){
        if(!eligible || !std::isfinite(proposed) || ms<lastTime ||
           (lastTime && ms-lastTime>250)){*this={};if(!eligible||!std::isfinite(proposed))return proposed;}
        lastTime=ms;
        if(!serial || weight<=0){
            hold=false;lastSerial=0;
            if(mode==1 && walking && standingSample(nativeHeadCm)){
                observed=ms;eye=proposed;
            }
            return delivered=proposed;
        }
        if(!hold || serial!=lastSerial){
            pinned=hold?delivered:(observed && ms>=observed && ms-observed<=450?eye:proposed);
            lastSerial=serial;hold=true;
        }
        return delivered=proposed+weight*(pinned-proposed);
    }
};

// Project the complete eye origin into the actor's current facing and floor
// basis. A new position or turn of the actor must move that origin immediately.
struct RelativeEye {
    float offset[3]{};
    bool valid=false;
    void remember(const float* eye,const float* root,const float* f,const float* l,const float* u) {
        for(int i=0;i<3;i++){
            const float* axis=i==0?f:i==1?l:u;
            offset[i]=(eye[0]-root[0])*axis[0]+(eye[1]-root[1])*axis[1]+(eye[2]-root[2])*axis[2];
        }
        valid=std::isfinite(offset[0])&&std::isfinite(offset[1])&&std::isfinite(offset[2]);
    }
    // Use the height provided by this frame's camera. The pose sample only
    // supplies the stance's horizontal offset from the actor.
    void followPlanar(float* eye,const float* root,const float* f,const float* l,const float* u,float weight) const {
        if(!valid || weight<=0)return;
        const float z=(eye[0]-root[0])*u[0]+(eye[1]-root[1])*u[1]+(eye[2]-root[2])*u[2];
        for(int i=0;i<3;i++){
            const float target=root[i]+f[i]*offset[0]+l[i]*offset[1]+u[i]*z;
            eye[i]+=weight*(target-eye[i]);
        }
    }
};
}
