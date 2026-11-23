#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>

// Preserve the wooden sword's observed hand attachment across a native stow.
// Never invent an offset, reuse another actor's sample, or move the scabbard.
namespace training_attachment {
struct Snapshot {
    uintptr_t hero=0,item=0; uint64_t epoch=0; int rig=0,slot=-1,joint=-1;
    float rotation[4]{},position[4]{};
    bool valid() const {
        if(!hero||!item||!epoch||rig!=634||slot!=7)return false;
        float norm=0;
        for(int k=0;k<4;k++){
            if(!std::isfinite(rotation[k])||!std::isfinite(position[k]))return false;
            norm+=rotation[k]*rotation[k];
        }
        return norm>.8f&&norm<1.2f;
    }
};
struct State {
    Snapshot hand{},parked{}; bool have=false,overridden=false;
    bool same(const Snapshot &s) const {
        return have&&s.hero==hand.hero&&s.item==hand.item&&s.epoch==hand.epoch;
    }
    bool plan(const Snapshot &s,bool active,Snapshot &desired) {
        if(!s.valid()){
            // A scene can temporarily provide no usable local pose. Refuse
            // writes, but do not erase this exact item's already-observed hand
            // fit. Any identity change still invalidates the cache immediately.
            if(!same(s)||s.rig!=634||s.slot!=7)*this={};
            return false;
        }
        if(!same(s))*this={};
        if(overridden && (s.joint!=616 ||
            std::memcmp(s.rotation,hand.rotation,sizeof s.rotation)||
            std::memcmp(s.position,hand.position,sizeof s.position)))overridden=false;
        if(!active){
            if(overridden){desired=parked;return true;}
            // A native hand pose, including a cutscene, can establish the fit.
            if(s.joint==616){hand=s;have=true;}
            return false;
        }
        if(s.joint==616){if(!overridden){hand=s;have=true;}return false;}
        if(!have || (s.joint!=582&&s.joint!=583))return false;
        desired=hand;return true;
    }
    void committed(const Snapshot &before,const Snapshot &after) {
        if(after.joint==616){parked=before;overridden=true;}
        else overridden=false;
    }
};
}
