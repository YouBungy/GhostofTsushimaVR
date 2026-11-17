#pragma once
#include <cstdint>

namespace locomotion_action {
constexpr uint64_t rollId=0xF64E1DFD6C32C8D1ull;
// Native launch/stop ownership, not the last launched child action. Callers
// synchronize publication across game and animation threads.
struct Roll {
    uintptr_t action=0,hero=0;uint32_t epoch=0;
    void launch(uintptr_t a,uintptr_t h,uint64_t id,uint32_t e) {
        // Pooled native actions can be reused without a stop reaching this hook.
        // A different child must preserve the roll, but reuse of the owned
        // object for another action cannot inherit its render ownership.
        if(action && ((a==action && id!=rollId) || h!=hero || e!=epoch))*this={};
        if(id==rollId && a && h){action=a;hero=h;epoch=e;}
    }
    void stop(uintptr_t a){if(a && action==a)*this={};}
    void mode(uintptr_t h,int m){if(h==hero && m!=16)*this={};}
    bool active(uintptr_t h,int m,uint32_t e)const{return action && h && h==hero && m==16 && e==epoch;}
};
inline bool rollRecoveryActive(uint64_t action,uint64_t stoppedAt) {
    // A launch hash persists after Stop; it cannot own a frozen render body.
    return action==0xA1D13458236F7621ull && stoppedAt==0;
}
inline bool running(uint64_t action) {
    // Unarmed variants and sword-held run measured in sustained live traces.
    return action==0x0F9E2026ECF871CEull || action==0x0B416D736565587Bull || action==0x0AAB48EEB3E70B63ull;
}
// 0.22.267 (owner, the opening, 16 Nov: "running caused the camera to drop"; simulator: Jin stands there under a1d1449af2a95cf1 /
// 2831873d736e92a1 and his run stays under 82c9ecb17be316f9 - none of the launches the lists here were measured from - so the run's posture
// drop, 10-17 cm, went into the view whole). A Jin the lists do not know is read from what he does instead, bounded so that nothing but an
// upright stand and an upright run can match: standing = still for 0.7 s with the head joint at a standing man's height; running = 3 m/s or
// more for 0.4 s (a walk is under 2.5, a dodge is over sooner) with the head no more than 30 cm under that standing height (a crouch, a slide,
// a crawl are far lower) and not above it.
inline bool uprightStanding(float speedMs,float headCm,uint64_t stillMs) {
    return speedMs<.1f && stillMs>=700 && headCm>=160.f && headCm<=185.f;
}
inline bool uprightRunning(float speedMs,float headCm,float standingCm,uint64_t fastMs) {
    return speedMs>=3.f && fastMs>=400 && standingCm>=160.f && headCm>=standingCm-30.f && headCm<=standingCm+3.f;
}
inline bool recovery(uint64_t action) {
    return action==0xA1D13458236F7621ull || action==0x183CAB97F2972D10ull
        || action==0x3E3ED9691056249Dull || action==0x75AD39729D9F6A78ull
        || action==0x215797DEDBFB2761ull || action==0x7DFA68B9558F5A2Dull
        || action==0x82C9ECB17BE316F9ull;
}
}
