#pragma once
#include <cstdio>
#include "gotvr_shared.h"
#include <cstring>
#include <cmath>

namespace render_tracking {
// Native stereo and a frozen AER pair own two render IDs. An AFW tick owns one. A held
// anchor is valid for both eyes of that pair, never for the next simulation.
inline bool earlyOwns(uint32_t first, uint32_t incoming, bool nativePair) {
    return incoming == first || (nativePair && incoming == first + 1u);
}
// Restore all tracking and UI from the simulated eye before applying the other
// eye's own pose and projection. A host publication between eyes is next tick's.
template<class Packet,class EyePair>
inline bool restoreSecondEye(Packet &packet,const Packet &first,const EyePair &pair,bool pairedMode,
                             int phase,bool swap,uint64_t firstTick,uint64_t tick){
    const auto frame=packet.frame;
    if(!pairedMode||phase!=1||!first.valid||first.epoch!=packet.epoch||firstTick!=tick||
       !earlyOwns(first.frame,frame,true)||!pair.ok||pair.epoch!=packet.epoch)return false;
    packet=first;packet.frame=frame;packet.phase=1;packet.eye=swap?0:1;
    packet.pose=pair.e[packet.eye];
    std::memcpy(packet.fov,pair.f[packet.eye],sizeof packet.fov);
    return true;
}
inline bool earlyAnchorFresh(uint32_t next, uint32_t previous) {
    const uint32_t age = next - previous;
    return age >= 1u && age <= 2u;
}
// A retained native camera orientation must retain its matching yaw
// compensation. Only explicit player turns may advance after that capture;
// current native-camera bleed belongs to the current native orientation.
inline float anchorHold(float capturedHold, float capturedTurn, float currentTurn) {
    return std::remainder(capturedHold + std::remainder(currentTurn-capturedTurn,360.f),360.f);
}
// Both the draw and the body job may run after the locomotion root has moved.
// Only motion the game actually applied belongs in the retained camera.
inline bool carryAnchor(const float point[3],const float from[3],const float to[3],
                        float unitsPerMeter,float out[3]) {
    float shift[3];
    float distance2=0.f;
    for(int i=0;i<3;++i) {
        shift[i]=to[i]-from[i];
        distance2+=shift[i]*shift[i];
    }
    if(!(unitsPerMeter>0.f) || !std::isfinite(unitsPerMeter) || !std::isfinite(distance2) ||
       distance2>=unitsPerMeter*unitsPerMeter) return false;
    for(int i=0;i<3;++i) out[i]=point[i]+shift[i];
    return std::isfinite(out[0]) && std::isfinite(out[1]) && std::isfinite(out[2]);
}
struct BodyCenter {
    float eye[3]{},root[3]{},pivot[2]{},hold=0.f,turn=0.f;
    bool early=false,paired=false;

    void capture(const float center[3],const float *tickRoot,const float camera[3],
                 float cameraHold,float playerTurn,bool pair) {
        std::memcpy(eye,center,sizeof eye);
        early=tickRoot!=nullptr;
        if(!early) return;
        std::memcpy(root,tickRoot,sizeof root);
        std::memcpy(pivot,camera,sizeof pivot);
        hold=cameraHold;turn=playerTurn;paired=pair;
    }
    bool locate(const float nowRoot[3],float unitsPerMeter,float nowHold,float nowTurn,
                bool holdAlternateCamera,float out[3]) const {
        if(!early) {
            std::memcpy(out,eye,sizeof eye);
            return std::isfinite(out[0]) && std::isfinite(out[1]) && std::isfinite(out[2]);
        }
        if(!carryAnchor(eye,root,nowRoot,unitsPerMeter,out)) return false;
        const float selectedHold=paired || holdAlternateCamera ? anchorHold(hold,turn,nowTurn) : nowHold;
        const float angle=std::remainder(selectedHold-hold,360.f)*0.01745329252f;
        if(!std::isfinite(angle)) return false;
        if(angle!=0.f) {
            // A player turn rotates the room-scale head offset around the
            // game camera. Jin changing his own facing does not rotate it.
            const float x=eye[0]-pivot[0],y=eye[1]-pivot[1];
            const float c=std::cos(angle)-1.f,s=std::sin(angle);
            out[0]+=c*x-s*y;out[1]+=s*x+c*y;
        }
        return std::isfinite(out[0]) && std::isfinite(out[1]);
    }
};
// One render's head, views and controller poses. Input edges still use the
// latest input packet; spatial consumers use this owned, matched-time copy.
struct Sample {
    GvPose head{},eye[2]{};
    float fov[2][4]{};
    GvHand hand[2]{};
    uint32_t valid=0,ticket=0,active=0,still=0,localOrigin=0;
    int64_t time=0,inputTime=0,inputSample=0;
    LONG seq=0;
    bool inputsValid=false;
};
enum class Result { unavailable, matched, reused, headOnly };
struct Cache {
    Sample previous{};
    uint32_t epoch=0;
    LONG recenter=0;
    Result read(GvShared &shared,uint32_t currentEpoch,Sample &out) {
        const LONG currentRecenter=shared.theaterRecenter;
        if(epoch!=currentEpoch || recenter!=currentRecenter){previous={};epoch=currentEpoch;recenter=currentRecenter;}
        Sample candidate{};bool headRead=false;
        for(int retry=0;retry<3;retry++) {
            Sample value{};
            const bool read=gvRead(&shared.poseSeq,[&] {
                value.seq=shared.poseSeq;value.head=shared.head;value.localOrigin=(uint32_t)shared.hostRecenterSeq;
                value.eye[0]=shared.eye[0];value.eye[1]=shared.eye[1];
                memcpy(value.fov,shared.fov,sizeof value.fov);
                value.valid=shared.poseValid;value.ticket=(uint32_t)shared.poseFrame;value.time=shared.displayTime;
                value.inputsValid=gvRead(&shared.inSeq,[&] {
                    value.hand[0]=shared.hand[0];value.hand[1]=shared.hand[1];
                    value.active=shared.inActive;value.still=shared.handStill;
                    value.inputTime=shared.inTime;value.inputSample=shared.inSamples;
                });
            });
            if(!read || !value.valid)continue;
            candidate=value;headRead=true;
            if(value.inputsValid && (!value.active || value.inputTime==value.time)) {
                previous=out=value;return Result::matched;
            }
        }
        if(!headRead)return Result::unavailable;
        // Compatibility with older hosts: their two publications can briefly
        // straddle an update. Retain one complete sample, never mix generations.
        if(previous.valid && previous.localOrigin==candidate.localOrigin && candidate.time>=previous.time && candidate.time-previous.time<=50000000) {
            out=previous;return Result::reused;
        }
        candidate.active=0;candidate.still=0;candidate.inputsValid=false;
        candidate.hand[0]={};candidate.hand[1]={};out=candidate;
        return Result::headOnly;
    }
};
}
