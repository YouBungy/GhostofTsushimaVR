#pragma once
#include <cstdint>
#include <cmath>

namespace input_context {
// Let the game's poll see a complete D-pad press even if a second input reader
// saw the physical release first. Focus follows the pulse and has its own lifetime.
struct StandoffTrigger {
    enum Stage { Mapping, Quiet, Challenge, FocusTap };
    uint64_t from=0, upUntil=0, focusFrom=0, focusUntil=0;
    bool held=false, needRelease=false;
    void interrupt(bool down) { *this={}; needRelease=down; }
    Stage step(uint64_t now,bool down,bool freshEdge,bool allowUp) {
        if (!down) needRelease=false;
        if (!allowUp) upUntil=0;
        if (down && freshEdge && !needRelease) {
            from=now; held=true; focusFrom=focusUntil=0;
            upUntil=allowUp ? now+140 : 0;
        }
        if (!down && held) {
            held=false;
            if (now-from < 220) {
                focusFrom=upUntil>now ? upUntil : now;
                focusUntil=focusFrom+150;
            }
        }
        if (now<upUntil) return Challenge;
        if (needRelease || (held && now-from<220)) return Quiet;
        if (!down && now>=focusFrom && now<focusUntil) return FocusTap;
        return Mapping;
    }
};
// Cinematic input ownership is independent of whether its picture is presented
// as a panel or native stereo. Do not infer it from letterbox pixels or a downed
// gameplay view. Native mode 6 precedes the applied visual handoff.
inline bool cinematicControls(bool flatObserver,bool standoff,bool enabled,int mode,bool applied) {
    return !flatObserver && !standoff && (applied || (enabled && mode==6));
}
// A mounted grip belongs either to a held game button or to the equipment
// gesture that claimed it. Entering a reserved area requires a new squeeze.
struct HorseCharge {
    enum State { NeedRelease, Ready, Held } state=NeedRelease;
    bool step(bool allowed,float grip,float on,float off) {
        if (!allowed || !std::isfinite(grip)) state=NeedRelease;
        else if (grip<=off) state=Ready;
        else if (state==Ready && grip>on) state=Held;
        return state==Held;
    }
};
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
