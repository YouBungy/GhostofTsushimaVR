#pragma once
#include <cstdio>
#include "gotvr_shared.h"
#include <cstring>
#include <cmath>

namespace render_tracking {
// A native tick owns two virtual render IDs, an AFW tick owns one. A held
// anchor is valid for both eyes of that pair, never for the next simulation.
inline bool earlyOwns(uint32_t first, uint32_t incoming, bool nativePair) {
    return incoming == first || (nativePair && incoming == first + 1u);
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
