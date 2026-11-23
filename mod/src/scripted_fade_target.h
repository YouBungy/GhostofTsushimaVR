#pragma once
#include <cstdint>

namespace scripted_fade_target {
// Only the cinematic fade target can bridge a torn membership snapshot.
// Activity input and native body ownership still use the current observation.
struct State {
    uintptr_t hero=0,scene=0;
    uint32_t epoch=0;
    uint64_t validAt=0,last=0;
    bool retained=false,haveClock=false;

    bool step(bool valid,bool cut,uintptr_t owner,uintptr_t nativeScene,
              uint32_t renderEpoch,bool alive,bool loaded,uint64_t now) {
        const bool rollback=haveClock && now<last;
        haveClock=true;last=now;
        if(rollback || !owner || !alive || !loaded) {
            retained=false;return false;
        }
        if(valid) {
            // A real exit always wins, including within the grace interval.
            retained=cut && nativeScene!=0;
            hero=owner;scene=nativeScene;epoch=renderEpoch;validAt=now;
            return cut;
        }
        if(!retained || owner!=hero || nativeScene!=scene || !nativeScene ||
           renderEpoch!=epoch || now<validAt || now-validAt>=150) {
            retained=false;return false;
        }
        return true;
    }
};
}
