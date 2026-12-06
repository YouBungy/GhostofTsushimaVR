#pragma once
#include "attack.h"
#include "support_grip.h"
#include <cstdint>
#include <cmath>

// Only for the adult pose publication. The attack and gesture producers keep
// their existing filter, controller history and timing.
namespace draw_visual {
// When the two grips point opposite the primary axis, millimetres of
// controller noise reverse the shortest-turn plane. Fade only this visually
// ambiguous arc, leaving the primary grip and the physical path unchanged.
inline float supportGain(float alignment) {
    if(alignment>=-.55f)return 1.f;
    if(!(alignment> -1.f))return 0.f;
    const float t=(1.f+alignment)/.45f;
    return t*t*(3.f-2.f*t);
}
struct Steering {
    // Separate histories keep a one-frame gap from restoring the raw flip.
    // The caller resets both together at every existing ownership boundary.
    support_grip::Steering physical{},display{};
};
// State changes before an ordinary draw has a free-hand transform. A
// repeated skin pass of that publication must not consume the transition.
inline bool pendingRelease(bool drawing, bool drawn, bool poseReady) {
    return drawing && drawn && !poseReady;
}
struct Sample {
    int64_t ns=0;
    uint64_t rig=0,scene=0;
    uint32_t epoch=0,origin=0,center=0;
    atk::V3 local{};  // measured grip, metres in LOCAL, before game locomotion
    float yaw=0;      // LOCAL-to-world heading, in radians
    bool valid() const {
        return ns>0 && std::isfinite(local.x+local.y+local.z+yaw);
    }
    bool follows(const Sample& old) const {
        if (!valid() || !old.valid() || ns<old.ns || ns-old.ns>100000000 ||
            rig!=old.rig || scene!=old.scene || epoch!=old.epoch ||
            origin!=old.origin || center!=old.center) return false;
        // Do not mistake the moving guard, the game root or a simulated stick
        // kick for lost tracking. Reject a discontinuity of the grip itself.
        const float dt=float(ns-old.ns)*1e-9f;
        return atk::len(atk::sub(local,old.local))<=fmaxf(.4f,16.f*dt);
    }
};
struct Follow {
    Sample last{};
    atk::Weight spring{};
    void clear() {last={};spring={};}
    atk::V3 step(const Sample& now, atk::V3 direction, float support, const atk::Cfg& cfg) {
        if(!now.follows(last)) spring.have=false;
        const float dt=spring.have ? float(now.ns-last.ns)*1e-9f : 0;
        if(spring.have && now.yaw!=last.yaw){
            // Transport both parts of the spring through actual player turns.
            // turnSeq also changes on the hidden draw kick with a still view.
            const float c=cosf(now.yaw-last.yaw),s=sinf(now.yaw-last.yaw);
            auto rotate=[&](atk::V3 a){return atk::v3(c*a.x-s*a.y,s*a.x+c*a.y,a.z);};
            spring.dir=rotate(spring.dir);
            spring.vel=rotate(spring.vel);
        }
        last=now;
        if(spring.have && dt==0) return spring.dir;
        return spring.step(direction,dt,support,cfg);
    }
};

// Freeze the release rotation once. The grip translates with the current
// solved hand from frame one, even if the game runs more than one skin job.
struct Handoff {
    int64_t start=0;
    float offset[9]{};
    void begin(int64_t ns,const float* rail,const float* free) {
        start=ns;
        for(int r=0;r<3;++r) for(int c=0;c<3;++c)
            offset[3*r+c]=rail[3*r]*free[3*c]+rail[3*r+1]*free[3*c+1]+rail[3*r+2]*free[3*c+2];
    }
    float remaining(int64_t ns) {
        if(start<=0 || ns<start || ns-start>=100000000) {start=0;return 0;}
        const float t=float(ns-start)*1e-8f;
        return 1.f-t*t*(3.f-2.f*t);
    }
};
}
