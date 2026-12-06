#pragma once
#include "game_layout.h"
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

// 22 Nov (owner, third headset run: "drawing my sword didn't draw it visually while time was frozen ... the sword STILL
// won't draw after"). His log, 19:38 run:
//  - In the frozen targeting lesson the game's katana model (Jin's gadget of slot 7) rode the hand joint 637 the whole
//    time and the mod put joint 637 into his hand, yet no blade showed: with game time frozen nothing remakes that
//    model's place from the joint. The update written for it on 21-22 Nov never ran and never said why - its search for
//    the gadget gave up after 64 of Jin's child entities (he has more: 0.19.80's note), with no log line.
//  - After the lesson the game put its sword away (the katana gadget back on the hip joint 592) and nine draw requests
//    in 13 s did not bring it out: in that scripted stretch the game does not answer the draw request. The mod shows the
//    blade only on joint 637, so the hand stayed empty. (Moving joint 592 instead carries the scabbard too - both
//    gadgets ride it - which is the scabbard he saw in his hand.)
// This file is the one place that knows where the katana gadget is: found on the game tick thread at the start of each
// tick (never from the pose job or the input thread - 0.22.65's crash was a child-list walk from the job), published
// for the others. When the VR katana is out of its scabbard and the game leaves its own on the hip, the mod hangs the
// katana gadget on the hand joint itself (one field of the gadget, the joint it rides) and hangs it back when the blade
// is home. The separate scabbard (slot 41) can ride either the hip or the game's sheathing prop socket.
namespace katana_gadget {
const uintptr_t gadgetVtableRva=GV_RVA(0x11f6c90);
constexpr int hipJoint=592,handJoint=637,katanaSlot=7;
constexpr int casePropJoint=639,caseSlot=41;
constexpr unsigned childLimit=512;
// How long the game gets to draw its own sword before the mod shows the blade itself. 22 Nov, fourth headset run (owner: "why is
// the WAIT to draw the sword so long"): 1000 -> 0. The blade leaves the scabbard with your hand; the game is still asked to draw.
constexpr uint64_t waitMs=0;

enum Why{Found=0,NoHero,NoChildList,BadChild,TooMany,Duplicate,NoKatana,NotJins,NotOnJoint};
inline const char *text(Why why){
    switch(why){
    case Found:return "found";
    case NoHero:return "Jin is not the adult rig first person holds";
    case NoChildList:return "Jin's child-entity list could not be read";
    case BadChild:return "a child entity in Jin's list could not be read";
    case TooMany:return "Jin's child-entity list did not end within 512 entries";
    case Duplicate:return "two of Jin's gadgets are katanas (slot 7)";
    case NoKatana:return "none of Jin's gadgets is the katana (slot 7)";
    case NotJins:return "the katana gadget's parent is not Jin";
    case NotOnJoint:return "the katana gadget is not attached to a joint";
    }
    return "?";
}
struct CaseMount {
    int joint=-1;
    unsigned char attached=0;
    float local[8]{};
};
inline bool sameMount(const CaseMount &a,const CaseMount &b){
    return a.joint==b.joint && a.attached==b.attached && !std::memcmp(a.local,b.local,sizeof a.local);
}
struct Seen {
    uintptr_t entity=0;
    uintptr_t casing=0;
    uintptr_t caseDefinition=0;
    CaseMount caseMount{};
    int joint=-1;
    unsigned children=0;
    Why why=NoHero;
    unsigned char flags=0;   // +0xE2; bit 2 = the game updates it
    float local[8]{};        // +0x110 rotation (a quaternion), +0x120 position, against the joint it rides
    bool ok()const{return why==Found&&entity!=0;}
};
template<class T> inline T field(const unsigned char *p,unsigned offset){T v{};std::memcpy(&v,p+offset,sizeof v);return v;}
// Jin's children: head hero+0x2C8, next child+0x40. A gadget: its class's vtable, definition +0x28 (slot at +0x330).
template<class Read> Seen find(uintptr_t base,uintptr_t hero,Read read){
    Seen s;if(!base||!hero)return s;
    uintptr_t child=0;
    if(!read(hero+0x2c8,&child,sizeof child)){s.why=NoChildList;return s;}
    Seen found;bool have=false,duplicateCasing=false;
    for(;child;++s.children){
        if(s.children==childLimit){s.why=TooMany;return s;}
        // 30 Nov 13:57 (owner: "ONE TIME I DREW THE SWORD ... NO SWORD APPEARED AT FIRST"; his log: for one whole life after a load, 112 s, the katana
        // was never found - no blade shown by the mod at the draw, none while the game aimed a bomb, and the block's clang "not among Jin's gear" five
        // times - and nothing said why; it was found again the moment he paused). Every child was read 0x130 bytes long before its class was known: a
        // smaller child whose bytes run into an unreadable page ended the whole search. Now the first 0x48 bytes (the class and the next child) are
        // read of every child, and the full gadget only of a gadget.
        unsigned char head[0x48];
        if((child&7)||!read(child,head,sizeof head)){s.why=BadChild;return s;}
        if(field<uintptr_t>(head,0)==base+gadgetVtableRva){
            unsigned char raw[0x130];
            if(!read(child,raw,sizeof raw)){s.why=BadChild;return s;}
            const uintptr_t definition=field<uintptr_t>(raw,0x28);int slot=-1;
            if(definition&&!(definition&7)&&!read(definition+0x330,&slot,sizeof slot))slot=-1;
            if(slot==caseSlot && field<uintptr_t>(raw,0x38)==hero){
                if(found.casing)duplicateCasing=true;
                found.casing=child;found.caseDefinition=definition;
                found.caseMount.joint=field<int>(raw,0xf0);found.caseMount.attached=raw[0xf4];
                std::memcpy(found.caseMount.local,raw+0x110,sizeof found.caseMount.local);
            }
            if(slot==katanaSlot){
                if(have){s.why=Duplicate;return s;}
                have=true;found.entity=child;found.joint=field<int>(raw,0xf0);found.flags=raw[0xe2];
                std::memcpy(found.local,raw+0x110,sizeof found.local);
                found.why=field<uintptr_t>(raw,0x38)!=hero?NotJins:!raw[0xf4]?NotOnJoint:Found;
            }
        }
        child=field<uintptr_t>(head,0x40);
    }
    if(!have)found.why=NoKatana;
    if(duplicateCasing || (found.caseMount.joint!=hipJoint && found.caseMount.joint!=casePropJoint))found.casing=0;
    found.children=s.children;return found;
}
inline bool finiteLocal(const float *local){
    for(int i=0;i<8;++i)if(!std::isfinite(local[i]))return false;
    const float q=local[0]*local[0]+local[1]*local[1]+local[2]*local[2]+local[3]*local[3];
    return std::isfinite(q)&&q>.0001f;
}
// Socket 639 belongs to the underlying sheathe animation. The physical casing is driven by
// 592 (including the skin override while carried). Only a verified native mount from this
// exact instance is used to bridge native detach/rebinds. A prop or detached
// state from an earlier hidden animation is never a cinematic handoff.
struct CasePolicy {
    uintptr_t entity=0,definition=0;
    CaseMount hip{};
    bool presentation=false,overridden=false;

    template<class Bind> bool step(const Seen &s,bool firstPerson,bool demand,Bind bind){
        if(!firstPerson){presentation=false;overridden=false;}
        if(!s.casing)return false;
        if(entity!=s.casing || definition!=s.caseDefinition){
            *this=CasePolicy{};entity=s.casing;definition=s.caseDefinition;
        }
        const CaseMount &at=s.caseMount;
        if(!finiteLocal(at.local))return false;
        const bool own=overridden && sameMount(at,hip);
        if(!own){
            overridden=false;
            if(at.attached && at.joint==hipJoint)hip=at;
        }
        if(!firstPerson){
            // Leave the present attachment alone. If the game directs a new
            // mount during the shot, that instruction takes ownership immediately.
            overridden=false;
            return false;
        }
        if(demand)presentation=true;
        if(!presentation || !hip.attached)return false;
        if(at.attached && at.joint==hipJoint)return true;
        if(!bind(at,hip))return false;
        overridden=true;return true;
    }
};
// The tick-start attachment pass can precede both restored animation
// palettes. Keep checking the SAME verified hip for a few producer ticks,
// even if its entity list was incomplete on entry. This never binds a joint.
struct BeltHandoff {
    uintptr_t entity=0,definition=0;
    uint64_t started=0;
    CaseMount hip{};
    void arm(const CasePolicy &from,uint64_t tick){
        *this={};
        if(from.entity && from.definition && from.hip.attached && from.hip.joint==hipJoint &&
           finiteLocal(from.hip.local)){
            entity=from.entity;definition=from.definition;hip=from.hip;started=tick;
        }
    }
    bool pending()const{return entity!=0;}
    bool check(const Seen &seen,uint64_t tick,bool heldAgain){
        if(!pending())return false;
        if(heldAgain || tick<started || tick-started>=6){*this={};return false;}
        if(!seen.casing)return false; // never dereference the saved address
        if(entity!=seen.casing || definition!=seen.caseDefinition || !sameMount(hip,seen.caseMount)){
            *this={};return false; // a new native mount always wins
        }
        return true;
    }
};
// When the mod itself hangs the katana on the hand joint, and when it hangs it back. Tick thread only.
struct Policy {
    enum Act{None,Arm,ToHand,ToHip};
    struct In {
        bool found=false;      // the katana gadget was found this tick
        int joint=-1;          // the joint it rides
        const float *local=nullptr;
        bool bladeOut=false;   // the VR katana is out of its scabbard (being drawn, drawn, going back) in first person
        bool canPlace=false;   // joint 637 can be put into the hand (its place in the scabbard is known, the rig is ready)
        bool gameOut=false;    // the game's own pose has its sword out right now
        uint64_t nowMs=0,tick=0;
    };
    bool forced=false;         // the gadget is on the hand joint because the mod put it there
    bool chordDead=false;      // the game left a draw unanswered: later draws show the blade at once, until the game draws by itself
    bool wroteLocal=false;     // the mod also gave it the hand joint's local place (to be put back with the hip's)
    bool handKnown=false,hipKnown=false;
    float handLocal[8]{},hipLocal[8]{};
    uint64_t outSince=0,armedTick=0;
    void reset(){*this=Policy{};}
    bool armed()const{return armedTick!=0;}
    Act step(const In &in){
        if(!in.found){forced=false;wroteLocal=false;outSince=0;armedTick=0;return None;}
        if(in.joint==handJoint){
            armedTick=0;
            if(!forced){   // the game's own attachment: learn how it sits there; the game answers draws again
                chordDead=false;outSince=0;
                if(in.local&&finiteLocal(in.local)){std::memcpy(handLocal,in.local,sizeof handLocal);handKnown=true;}
                return None;
            }
            // Ours. It stays while the blade is out; and while the game's own pose has its sword out the game may have
            // drawn in the meantime - its own put-away then hangs it back on the hip.
            if(in.bladeOut||in.gameOut)return None;
            forced=false;outSince=0;return ToHip;
        }
        forced=false;
        if(in.joint!=hipJoint){wroteLocal=false;outSince=0;armedTick=0;return None;}   // some other joint: the game's business
        wroteLocal=false;
        if(in.local&&finiteLocal(in.local)){std::memcpy(hipLocal,in.local,sizeof hipLocal);hipKnown=true;}
        if(!in.bladeOut||!in.canPlace){outSince=0;armedTick=0;return None;}
        if(!outSince)outSince=in.nowMs;
        if(!chordDead&&in.nowMs-outSince<waitMs){armedTick=0;return None;}   // the game's own draw comes first
        // One tick with joint 637 already placed in the hand, then the gadget is hung on it: never a frame at the place
        // the game parks the unused joint (the model origin).
        if(!armedTick||armedTick==in.tick){armedTick=in.tick;return Arm;}
        armedTick=0;forced=true;chordDead=true;return ToHand;
    }
};
// Published by the tick thread for the pose job and the input thread.
struct Shared {
    std::atomic<uintptr_t> entity{0};
    std::atomic<int> joint{-1},armed{0},forced{0};
    std::atomic<uint64_t> seenTick{0};
    void publish(const Seen &seen,int jointNow,bool armedNow,bool forcedNow,uint64_t tick){
        entity.store(seen.ok()?seen.entity:0,std::memory_order_relaxed);
        joint.store(seen.ok()?jointNow:-1,std::memory_order_relaxed);
        armed.store(seen.ok()&&armedNow?1:0,std::memory_order_relaxed);forced.store(seen.ok()&&forcedNow?1:0,std::memory_order_relaxed);
        seenTick.store(tick,std::memory_order_release);
    }
    bool fresh(uint64_t tick)const{const uint64_t seen=seenTick.load(std::memory_order_acquire);return seen&&tick>=seen&&tick-seen<=3;}
    bool onHand(uint64_t tick)const{return fresh(tick)&&joint.load(std::memory_order_relaxed)==handJoint;}
    // joint 637 is to be placed by the mod: the katana rides it, or is about to
    bool handWanted(uint64_t tick)const{return fresh(tick)&&(joint.load(std::memory_order_relaxed)==handJoint||armed.load(std::memory_order_relaxed)!=0);}
};
}
