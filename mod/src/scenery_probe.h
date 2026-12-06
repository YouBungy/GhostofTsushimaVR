#pragma once
#include "contact_pose.h"
#include "segment_query.h"
#include "scenery_strike.h"

// The posed blade can stop on a native collision shell while the native
// damageable surface is a separate collider. Keep actual material trajectories,
// then ask the game's segment query which solid and damageable faces they cross.
namespace scenery_probe {
using namespace contact_constraints;
struct Trace { segment_query::Ray ray{};V relativeVelocity{},worldVelocity{}; };
struct Batch {
    static constexpr unsigned capacity=32;
    Trace paths[capacity]{};
    unsigned count=0;
    uint64_t rig=0,continuity=0,stroke=0,at=0;
    float units=0;
};
inline void paths(Batch &out,const contact_runtime::Frame &prior,const contact_runtime::Frame &shown,
                  const contact_runtime::Frame &next,const float *oldNode,const float *newNode,float units,
                  uint64_t rig,uint64_t continuity,uint64_t at){
    if(!rig||!continuity||!at||!prior.playerBlade||!next.playerBlade||prior.holder>=2||next.holder!=prior.holder||
       prior.epoch!=next.epoch||shown.epoch!=prior.epoch||shown.holder!=prior.holder||shown.time!=prior.time||
       next.time<=prior.time||next.time-prior.time>100000000ull||next.time-prior.time<1000000ull)return;
    const auto &a=prior.hand[prior.holder],&b=next.hand[next.holder],&screen=shown.hand[prior.holder];
    if(!a.valid||!b.valid||!screen.valid||!a.item||a.item!=b.item||screen.item!=a.item||
       a.weapons!=b.weapons||screen.weapons!=a.weapons||a.weapons>8)return;
    contact_pose::Basis oldBasis,newBasis;
    if(!oldBasis.set(oldNode,units)||!newBasis.set(newNode,units))return;
    if(out.count&&(out.rig!=rig||out.continuity!=continuity||out.units!=units))return;
    const V oldOrigin{oldNode[12]/units,oldNode[13]/units,oldNode[14]/units};
    const V newOrigin{newNode[12]/units,newNode[13]/units,newNode[14]/units};
    const float invDt=1e9f/float(next.time-prior.time);
    for(unsigned i=0;i<b.weapons;++i){
        const auto &p=a.weapon[i],&q=b.weapon[i],&v=screen.weapon[i];
        if(p.gripHardware||q.gripHardware||v.gripHardware)continue;
        const float span=length(sub(p.b,p.a));
        if(!std::isfinite(span)||span<=0||span>1.3f)continue;
        const unsigned steps=std::clamp(unsigned(std::ceil(span/.09f)),1u,12u);
        for(unsigned s=0;s<=steps;++s)for(int edge:{-1,1}){
            if(edge==1&&length(p.halfWidth)<.001f)continue;
            const float t=float(s)/steps;
            const auto station=[&](const contact_runtime::Capsule &c){return add(add(c.a,mul(sub(c.b,c.a),t)),mul(c.halfWidth,float(edge)));};
            const V from=station(p),to=station(q),displayed=station(v);
            if(!finite(from)||!finite(to)||!finite(displayed)||length(sub(from,displayed))>.025f)continue;
            const V delta=sub(to,from);
            const V carried=add(newOrigin,newBasis.worldVector(oldBasis.modelVector(sub(from,oldOrigin))));
            const V worldVelocity=mul(delta,invDt),relativeVelocity=mul(sub(to,carried),invDt);
            if(length(delta)>.65f||length(worldVelocity)<scenery_strike::minimumSpeed||
               length(relativeVelocity)<scenery_strike::minimumSpeed||out.count==Batch::capacity)continue;
            // Trace the leading edge of the blade's measured rounded skin. Its
            // centreline can still be outside at the instant the steel lands.
            if(!std::isfinite(p.radius)||!std::isfinite(q.radius)||p.radius<=0||q.radius<=0||p.radius>.05f||q.radius>.05f)continue;
            const V direction=mul(delta,1.f/length(delta));
            const V start=add(from,mul(direction,p.radius)),end=add(to,mul(direction,q.radius));
            out.rig=rig;out.continuity=continuity;out.stroke=next.time;out.at=at;out.units=units;
            auto &path=out.paths[out.count++];
            for(unsigned k=0;k<3;++k){path.ray.from[k]=start[k]*units;path.ray.to[k]=end[k]*units;}
            path.worldVelocity=worldVelocity;path.relativeVelocity=relativeVelocity;
        }
    }
}
struct Selection {unsigned path=0; bool found=false; float fraction=2.f;};
inline void consider(Selection &winner,const Trace &path,unsigned i,const segment_query::Hit &solid,
                     const segment_query::Hit &cut,float units,bool sameDoorShell=false){
    if(!solid.touching||!cut.touching||cut.fraction<=.0001f||cut.fraction>=winner.fraction||units<=0)return;
    const V to{path.ray.to[0],path.ray.to[1],path.ray.to[2]},from{path.ray.from[0],path.ray.from[1],path.ray.from[2]};
    // A positively verified member of the same door may cover its damage skin.
    // For anything else permit only floating-point agreement at the same face.
    if(!sameDoorShell&&(cut.fraction-solid.fraction)*length(sub(to,from))>.00005f*units)return;
    const V normal{cut.normal[0],cut.normal[1],cut.normal[2]};
    if(!unit(normal)||-dot(path.worldVelocity,normal)<scenery_strike::minimumSpeed||
       -dot(path.relativeVelocity,normal)<scenery_strike::minimumSpeed)return;
    winner={i,true,cut.fraction};
}
}
