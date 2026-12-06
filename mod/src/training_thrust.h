#pragma once
#include "game_layout.h"
#include <cstdint>
#include <cstring>
// Input/action ownership for a physical thrust in the child tutorial. The hit
// payload alone does not request the native charged action the tutorial watches.
namespace training_thrust {
constexpr uint64_t piercingAction=0xc558a731906f1fe0ULL;
constexpr uint64_t piercingHit=0x150cf80d26dc7606ULL;
inline bool isPiercingHit(uint64_t id) {
    // Both exact contacts occurred under the same native Piercing action in
    // the owner's complete child lesson, with the same seven thrust tags.
    return id==piercingHit || id==0x150cf80d26dc7608ULL;
}
// Native child controls: 400 ms still selects Piercing, but its unmodified
// preparation adds ~190 ms. A private, verified preparation at 2x selects the
// SAME action at release (~406 ms). Short 150 ms holds select a plain heavy.
constexpr unsigned holdMs=400, lifeMs=1800;
constexpr float preparationRate=2.f;
struct Context { uintptr_t hero=0; uint64_t epoch=0; bool training=false; };
// An ordinary heavy only needs a native down edge. End its synthetic hold once
// the game's heavy-start action acknowledges that edge, not after a wall-clock
// guess that can either miss a slow tick or add another charge delay.
struct Tap {
    static constexpr uint64_t startAction=0x32a96dd3f27e8e6eULL;
    // All six recorded second-heavy contacts begin through this preparation,
    // not startAction. This is a tap acknowledgement only: it must not widen
    // the distinct thrust preparation's validated layout or acceleration.
    static constexpr uint64_t secondStartAction=0xc1596299d4f9a325ULL;
    Context owner{}; uint64_t serial=0,from=0,until=0; bool acknowledged=false;
    void begin(Context c,uint64_t seq,uint64_t first,uint64_t last) {
        owner=c;serial=seq;from=first;until=last;acknowledged=false;
    }
    bool current(Context c,uint64_t now,uint64_t seq) const {
        return c.training && c.hero && c.epoch && c.hero==owner.hero &&
            c.epoch==owner.epoch && serial && seq==serial && now>=from && now<until;
    }
    bool launch(Context c,uint64_t now,uint64_t seq,uint64_t id) {
        if(!current(c,now,seq)||acknowledged||
           (id!=startAction && id!=secondStartAction))return false;
        acknowledged=true;return true;
    }
    bool release(Context c,uint64_t now,uint64_t seq) const {
        return acknowledged&&current(c,now,seq);
    }
};
struct Request {
    Context owner{}; uint64_t at=0, inputAt=0, launched=0, inputSerial=0, stroke=0;
    bool prepared=false;
    bool current(Context c,uint64_t now) const {
        return c.training && c.hero && c.epoch && c.hero==owner.hero &&
            c.epoch==owner.epoch && at && now>=at && now-at<lifeMs;
    }
    bool holding(Context c,uint64_t now) const {
        return current(c,now) && now<inputAt+holdMs;
    }
    // The 1.8 s lifetime guards the same input's duplicate native events.
    // A replaced input cannot still own the button. If no native action
    // launched, a later physical stroke can retry once Jin is free again.
    bool retireInactive(Context c,uint64_t now,uint64_t serial,uint64_t nextStroke,bool nativeBusy) {
        if(!current(c,now) || !inputSerial)return false;
        const bool superseded=serial!=inputSerial;
        const bool missed=!launched && stroke && nextStroke && stroke!=nextStroke &&
            !nativeBusy && !holding(c,now);
        if(!superseded && !missed)return false;
        *this={};return true;
    }
    bool begin(Context c,uint64_t now,unsigned releaseGap=0) {
        if(!c.training || !c.hero || !c.epoch || !now || current(c,now))return false;
        owner=c;at=now;inputAt=now+releaseGap;launched=inputSerial=stroke=0;prepared=false;return true;
    }
    bool launch(Context c,uint64_t now,uint64_t id) {
        if(!current(c,now)||id!=piercingAction||now<inputAt||launched)return false;
        launched=now;return true;
    }
    // A native telegraph can reach its contact point before the physical blade.
    // Only that exact rejected input may be retired so the later real contact
    // can request a fresh native action; never prolong a still-held preparation.
    bool retireMiss(Context c,uint64_t now,uint64_t serial) {
        if(!current(c,now)||!launched||!serial||serial!=inputSerial)return false;
        *this={};return true;
    }
    // A native hit consumed its one-use physical-contact authorization. A different
    // stroke may start another finite hold without waiting out duplicate life.
    // The caller must prove completion with the same actor/epoch/input gate.
    bool retireDelivered(Context c,uint64_t now,uint64_t serial,bool delivered) {
        return delivered && retireMiss(c,now,serial);
    }
    // Only the matching native animation's duplicate hit is held off. The VR
    // contact still uses the complete native hit path and its normal guard rules.
    bool duplicate(Context c,uint64_t now,uintptr_t attacker,uint64_t hit,bool injected) const {
        return !injected && current(c,now) && launched && now>=launched &&
            attacker==owner.hero && isPiercingHit(hit);
    }
};
// Validate the exact live action after native launch. Never edit shared action
// assets, global input clocks, the actual strike, or an adult/foreign request.
// Failed reads/signatures retain native preparation and the proven 400 ms hold.
template<class Read>
bool prepare(Request &r,Context c,uint64_t now,uint64_t serial,
             uintptr_t action,uintptr_t base,Read read) {
    if(!r.holding(c,now) || now<r.inputAt || r.launched || r.prepared ||
       !r.inputSerial || serial!=r.inputSerial || !action || !base)return false;
    uintptr_t vtable=0,actor=0,definition=0;uint64_t id=0;float rate=0;
    const uint8_t signature[]={0x0f,0x57,0xc0,0x0f,0x2f,0xc8,0x73,0x08,
        0xf3,0x0f,0x10,0x0d,game_layout::guardByte(0x80, 0x90),game_layout::guardByte(0xdf, 0x24),game_layout::guardByte(0x9a, 0x9c),0x00};
    uint8_t actual[sizeof signature]{};
    if(!read(action,&vtable,sizeof vtable) || vtable!=base+GV_RVA(0x1215428) ||
       !read(action+0x38,&actor,sizeof actor) || actor!=c.hero ||
       !read(action+0x28,&definition,sizeof definition) || !definition ||
       !read(definition+0x18,&id,sizeof id) || id!=Tap::startAction ||
       !read(action+0x138,&rate,sizeof rate) || rate!=1.f ||
       !read(base+GV_RVA(0x9ee6e0),actual,sizeof actual) ||
       std::memcmp(actual,signature,sizeof actual))return false;
    r.prepared=true;return true;
}
}
