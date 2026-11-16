#pragma once
#include <cstdint>
#include <cmath>

namespace input_context {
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
