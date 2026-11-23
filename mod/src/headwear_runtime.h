#pragma once
#include "headwear_pose.h"

// Pose ownership for the optional hat renderer. The caller serializes access.
// A previous palette is selected by its native identity, never by alternating
// eyes or assuming that two consecutive render calls contain different poses.
namespace headwear_runtime {
struct Pose {
    uintptr_t owner=0,buffer=0;uint64_t epoch=0;uint32_t frame=0,renderEpoch=0;
    unsigned count=0;bool ready=false;headwear_pose::Saved head;
    float final[headwear_pose::capacity*16]{};
};
struct Palette {
    uintptr_t owner=0,native=0,source=0;uint64_t epoch=0;
    uint32_t frame=0,renderEpoch=0;unsigned count=0;float offset=0,units=0;
    bool ready=false;float world[16]{},rows[headwear_pose::capacity*12]{};
    bool matches(uintptr_t who,uint64_t generation,uint32_t render,uintptr_t palette,
                 uintptr_t cpu,unsigned n,float y,float scale)const {
        return ready&&owner==who&&epoch==generation&&renderEpoch==render&&native==palette&&
            source==cpu&&count==n&&offset==y&&units==scale;
    }
};
inline bool fresh(uint32_t now,uint32_t then){return uint32_t(now-then)<=2;}
// AAD450 sets its history bit only for a moving draw with renderer+21 bit40
// and a nonempty native previous CPU palette (AAD4D4..AAD4FC). Unknown inputs
// conservatively retain the paired-history requirement. This is native data
// use, not a color/shadow pass classification.
inline bool historyRequired(bool moving,bool rendererKnown,unsigned rendererFlags,
                            bool previousKnown,uintptr_t previousSource){
    if(!moving||(rendererKnown&&!(rendererFlags&0x40))||(previousKnown&&!previousSource))return false;
    return true;
}
inline bool compatible(const Palette &current,const Palette &previous){
    return current.ready&&previous.ready&&current.owner==previous.owner&&current.epoch==previous.epoch&&
        current.renderEpoch==previous.renderEpoch&&current.count==previous.count&&
        current.offset==previous.offset&&current.units==previous.units&&fresh(current.frame,previous.frame);
}
// Only these two reads inside the verified per-part binder may substitute a
// palette. Other descriptor requests (including nested draws) pass through.
struct Scope {
    uintptr_t current=0,previous=0;int currentDescriptor=-1,previousDescriptor=-1;
    int select(uintptr_t handle,uintptr_t returnRva)const {
        if(returnRva==0xaad536&&handle==current)return currentDescriptor;
        if(returnRva==0xaad57c){
            if(handle==current)return currentDescriptor; // native history fallback
            if(handle==previous)return previousDescriptor;
        }
        return -1;
    }
};
}
