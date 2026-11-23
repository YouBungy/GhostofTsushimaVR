#pragma once
#include <cstdint>
#include <cmath>

namespace input_context {
// Cinematic input ownership is independent of whether its picture is presented
// as a panel or native stereo. Do not infer it from letterbox pixels or a downed
// gameplay view. Native mode 6 precedes the applied visual handoff.
inline bool cinematicControls(bool flatObserver,bool standoff,bool enabled,int mode,bool applied) {
    return !flatObserver && !standoff && (applied || (enabled && mode==6));
}
// A recent death is not current permission to reinterpret dodge as revive.
inline bool ironWill(bool valid, float health, bool flat) {
    return !flat && valid && std::isfinite(health) && health <= 0.5f;
}
// Capacitive finger contact and a sustained item grip do not request native
// body animation. Count deliberate actions, not the hand-pose bitfield.
inline bool idleActivity(uint32_t buttons,uint32_t actionMask,float trigger,float x,float y,float dead) {
    return (buttons & actionMask)!=0 || trigger>.15f || std::hypot(x,y)>dead;
}
// A press used to dismiss a menu is owned by that menu until released.
// Only the caller's discrete action mask is quarantined; held grips and
// analog locomotion keep their independent ownership.
struct MenuRelease {
    uint32_t blocked[2]{};
    uint32_t filter(unsigned hand,uint32_t raw,bool flat,bool leaving,uint32_t actions) {
        if(hand>1)return raw;
        if(flat){blocked[hand]=0;return raw;}
        if(leaving)blocked[hand]|=raw&actions;
        blocked[hand]&=raw;
        return raw&~blocked[hand];
    }
};
}
