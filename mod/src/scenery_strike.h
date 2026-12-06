#pragma once
#include <cmath>
#include <cstdint>

// A fresh, measured steel contact can be drained once on the game thread.
// Positions are absolute metres. Native actor and collider identities are
// revalidated there before the game's own authored scenery action is invoked.
namespace scenery_strike {
constexpr float minimumSpeed=1.8f;
constexpr uint64_t lifetimeMs=100;
// Retail adult katana light cut 74bf08798839b183. The native hit record's
// +F0/+F8 list is copied to the scenery response by 84B731. This is also the
// authored cut saved in the shipped cbt_rec_light, available on a fresh save.
constexpr uint64_t katanaLightTags[]={0x108370f7d3cULL,0x2aa56e558ULL,0x2a4612bdcULL};
struct Hit {
    uintptr_t actor=0;
    uint64_t rig=0,stroke=0,continuity=0,at=0;
    float point[3]{};
    uintptr_t collider=0,shape=0;int row=-1;
};
struct Ledger {
    struct Entry { Hit hit{}; bool used=false; } entries[8]{};
    static bool finitePoint(const float *p){return std::isfinite(p[0])&&std::isfinite(p[1])&&std::isfinite(p[2]);}
    void arm(const Hit &h,float towardSurface,float towardPlayerRelative,bool separated){
        if(!h.actor||!h.rig||!h.stroke||!h.continuity||!h.at||!separated||!finitePoint(h.point)||
           !std::isfinite(towardSurface)||!std::isfinite(towardPlayerRelative)||
           towardSurface<minimumSpeed||towardPlayerRelative<minimumSpeed)return;
        Entry *free=nullptr;
        for(auto &e:entries){
            if(e.hit.rig==h.rig&&e.hit.continuity==h.continuity&&e.hit.actor==h.actor&&
               h.at>=e.hit.at&&h.at-e.hit.at<=lifetimeMs)return;
            if(!free&&(!e.hit.at||e.hit.rig!=h.rig||e.hit.continuity!=h.continuity||h.at<e.hit.at||h.at-e.hit.at>lifetimeMs))free=&e;
        }
        if(free)*free={h,false};
    }
    bool take(uint64_t rig,uint64_t continuity,uint64_t now,Hit &out){
        for(auto &e:entries){
            const auto &a=e.hit;
            if(e.used||!a.at)continue;
            e.used=true;
            if(a.rig==rig&&a.continuity==continuity&&now>=a.at&&now-a.at<=lifetimeMs){out=a;return true;}
        }
        return false;
    }
};
// Privately solved intermediate poses belong to a single game tick. Keep their
// measured crossings until the original tick has validated the same world.
struct TrialContacts {
    struct Contact { Hit hit{}; float approach=0, relative=0; } contacts[8]{};
    unsigned count=0;
    void add(const Hit &hit,float approach,float relative){
        for(unsigned i=0;i<count;++i)if(contacts[i].hit.actor==hit.actor)return;
        if(count<8)contacts[count++]={hit,approach,relative};
    }
};
}
