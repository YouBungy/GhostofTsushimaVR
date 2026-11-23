#pragma once
#include <cstdint>

// The mapped executable names class 304 CAnimLadder. Its concrete vtable's
// +0x20 getter returns 304, and its constructor uses the same CAnimAction base
// as the existing launch/stop hooks. Track actual occurrences, never clip hashes
// or a broad Parkour/controller mode (which also describes beams and ledges).
namespace ladder_policy {
constexpr int animationClass=304;
class Actions {
    struct Entry{uintptr_t actor=0,object=0;};
    Entry entries[8]{};
public:
    void reset(){for(auto &e:entries)e={};}
    void stop(uintptr_t object){for(auto &e:entries)if(e.object==object)e={};}
    void launch(uintptr_t actor,uintptr_t object,int type){
        stop(object); // a reused pointer with another class is a different action
        if(!actor||!object||type!=animationClass)return;
        for(auto &e:entries)if(!e.object){e={actor,object};return;}
        reset(); // incomplete lifetime coverage cannot authorize body ownership
    }
    bool active(uintptr_t actor)const{
        if(!actor)return false;
        for(const auto &e:entries)if(e.actor==actor&&e.object)return true;
        return false;
    }
};
// A scripted activity suppresses walking; a ladder must keep its native movement
// input. Reusing the body-ownership path must not accidentally freeze the ladder.
inline bool blockMovement(bool nativeBody,bool ladder){return nativeBody&&!ladder;}
}
