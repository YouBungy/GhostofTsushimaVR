#pragma once
#include <cstdint>

// 22 Nov (owner, fourth headset run: "when I tried to put my sword away an attack animation happened"; then: "a recognized
// swing should be required for finishers"). His log: the blade met a crawling enemy at 648766046 on its way to the scabbard
// and the 0.22.134 rule pressed the attack button for the game's finisher; 31 ms later the tip was in the scabbard's mouth.
// Two rules now:
//  - the touch asks for the finisher only inside a recognised swing (the same 500 ms the "blade passed near" rule uses);
//  - the press waits 80 ms and is dropped if the katana is no longer free in the hand by then (it is going into the
//    scabbard, or was let go). That second rule is needed for his case: the move to the scabbard was itself recognised
//    as a swing ("stroke recognized 296 ms ago").
namespace crawl_finisher {
constexpr uint64_t swingWindowMs=500,holdMs=80,lateMs=400;
inline bool swingRecent(uint64_t now,uint64_t swingAt){return swingAt&&now>=swingAt&&now-swingAt<swingWindowMs;}
enum Decision{Wait,Press,Cancel};
struct Pending {
    uint64_t at=0;uintptr_t enemy=0;
    bool waiting()const{return at!=0;}
    void ask(uint64_t now,uintptr_t who){at=now?now:1;enemy=who;}
    // katanaDrawn: the VR katana is free in the hand right now (not being drawn, not going back, not sheathed)
    Decision step(uint64_t now,bool katanaDrawn){
        if(!at)return Wait;
        if(now<at||now-at>=lateMs||!katanaDrawn){at=0;return Cancel;}
        if(now-at<holdMs)return Wait;
        at=0;return Press;
    }
};
}
