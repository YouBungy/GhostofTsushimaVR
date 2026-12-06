#pragma once
#include "contact_runtime.h"

namespace contact_palm_egress {
using namespace contact_constraints;

// With both endpoints moving linearly, projection on any fixed axis gives a
// lower bound throughout the interval. If the old capsules already overlap,
// the closest-point axis only permits motion that improves their old distance.
inline bool segmentLeaves(const contact_scene::Surface &limb,V a,V b,V nextA,V nextB,float oldRadius,float radius,bool chest=false){
    if(!finite(a)||!finite(b)||!finite(nextA)||!finite(nextB)||!std::isfinite(oldRadius)||
       !std::isfinite(radius)||oldRadius<=0||radius<=0)return false;
    const auto blend=[](V start,V end,float t){return add(start,mul(sub(end,start),t));};
    const auto endpoints=[&](float t,V &p,V &q,V &x,V &y){
        p=blend(a,nextA,t);q=blend(b,nextB,t);
        x=blend(limb.bodyPreviousA,limb.a,t);y=blend(limb.bodyPreviousB,limb.b,t);
    };
    const auto separation=[&](float t){
        V p,q,x,y;endpoints(t,p,q,x,y);
        float u,v;return contact_scene::closestLinks(p,q,x,y,u,v);
    };
    const auto projected=[&](float t,V axis){
        V p,q,x,y;endpoints(t,p,q,x,y);
        const float skin=(1-t)*(oldRadius+limb.bodyPreviousRadius)+t*(radius+limb.radius);
        return std::min(dot(axis,p),dot(axis,q))-std::max(dot(axis,x),dot(axis,y))-skin;
    };
    // Match the half-millimetre skin tolerance of the prior accepted arm.
    if(chest&&length(separation(0))<oldRadius+limb.bodyPreviousRadius-.0005f)return false;
    constexpr float tolerance=.00001f;
    for(unsigned i=0;i<4;++i){
        const float lo=i*.25f,hi=lo+.25f;
        V axis;if(!contact_geometry::normal(separation(lo),axis))return false;
        const float before=projected(lo,axis),after=projected(hi,axis);
        if(before < -tolerance){
            if(after<=before+tolerance)return false;
        }else if(after < -tolerance){
            // Changing contact normals can still have a common separating axis.
            if(!contact_geometry::normal(separation(hi),axis)||
               projected(lo,axis)<-tolerance||projected(hi,axis)<-tolerance)return false;
        }
    }
    return length(separation(1))>=radius+limb.radius+tolerance;
}

inline bool skinLeaves(const contact_scene::Surface &limb,const contact_runtime::Frame &old,
                       const contact_runtime::Frame &end,V sceneOrigin,unsigned side,uint64_t torso=0){
    if(side>1||!finite(sceneOrigin)||limb.kind!=Kind::Player||limb.form!=contact_scene::Form::Capsule||
       !limb.bodyHistory||(torso?(limb.id!=torso||limb.attachedHandMask!=0):limb.attachedHandMask!=(1u<<(1-side)))||old.time>=end.time||
       limb.bodyPreviousTime!=old.time||limb.bodyTime!=end.time||
       !std::isfinite(limb.radius)||!std::isfinite(limb.bodyPreviousRadius)||limb.radius<=0||limb.bodyPreviousRadius<=0)return false;
    const auto &was=old.hand[side],&now=end.hand[side];
    if(!was.palmTracked||!now.palmTracked||!was.shape.count||was.shape.count>std::size(was.shape.pads)||was.shape.count!=now.shape.count)return false;
    const V start=sub(was.palm,sceneOrigin),finish=sub(now.palm,sceneOrigin);
    for(unsigned i=0;i<was.shape.count;++i){
        const auto &a=was.shape.pads[i],&b=now.shape.pads[i];
        if(a.parent!=b.parent)return false;
        const V p=add(start,a.offset),nextP=add(finish,b.offset);
        if(!segmentLeaves(limb,p,p,nextP,nextP,a.radius,b.radius,torso!=0))return false;
        if(a.parent<0)continue;
        if(unsigned(a.parent)>=i)return false;
        const auto &base=was.shape.pads[a.parent],&newBase=now.shape.pads[b.parent];
        if(!segmentLeaves(limb,p,add(start,base.offset),nextP,add(finish,newBase.offset),
                          std::min(a.radius,base.radius),std::min(b.radius,newBase.radius),torso!=0))return false;
    }
    return true;
}

// A held sword can stay fixed while the chest and shoulder move away. Certify
// the real pads and links of both palms before allowing that existing contact
// to open. The sword, other body parts and scenery still take the full sweep.
inline bool clearHeldWrist(const contact_runtime::Frame &from,const contact_runtime::Frame &to,
                           contact_scene::Scene &scene,contact_scene::SweptBounds &tested,
                           uint64_t torso,contact_runtime::GripPathContact &hit){
    const auto clear=[&](const contact_scene::Scene &posed){
        return contact_runtime::clearGripPath(from,to,posed,&tested,true,true,0,false,0,0,nullptr,&hit,true);
    };
    if(clear(scene))return true;
    if(!(torso>>63)||(torso&31u)||from.support||to.support||from.holder!=to.holder||to.holder>1||hit.side!=to.holder||
       hit.part!=Part::Hand||!hit.hit.touching||hit.hit.kind!=Kind::Player||hit.hit.surface!=torso||
       hit.hit.fraction>.00001f)return false;
    for(size_t i=0;i<scene.surfaces.size();++i){
        const auto &chest=scene.surfaces[i];
        if(!chest||chest->id!=torso||!skinLeaves(*chest,from,to,scene.origin,0,torso)||
           !skinLeaves(*chest,from,to,scene.origin,1,torso))continue;
        auto certified=scene;
        auto part=std::make_shared<contact_scene::Surface>(*chest);
        part->parts&=~1u;
        certified.surfaces[i]=std::move(part);
        if(!clear(certified))return false;
        scene=std::move(certified);return true;
    }
    return false;
}

// Only the measured open palm can depart its own prior overlap with the named
// opposite limb. The weapon, the holding hand, all scenery and all other body
// contacts still have to pass the original ordered sweep.
inline bool clearIndependentPalm(const contact_runtime::Frame &from,const contact_runtime::Frame &to,
                                 const contact_scene::Scene &scene,contact_scene::SweptBounds &tested,
                                 contact_runtime::GripPathContact &first){
    if(contact_runtime::clearGripPath(from,to,scene,&tested,true,false,0,false,0,0,nullptr,&first,true))return true;
    const unsigned free=1-to.holder;
    if(to.holder>1||to.support||from.support||!first.hit.touching||first.hit.kind!=Kind::Player||
       first.side!=free||first.part!=Part::Hand||first.hit.fraction>.00001f)return false;
    for(size_t i=0;i<scene.surfaces.size();++i){
        const auto &part=scene.surfaces[i];
        if(!part||part->id!=first.hit.surface||!skinLeaves(*part,from,to,scene.origin,free))continue;
        auto qualified=scene;
        auto limb=std::make_shared<contact_scene::Surface>(*part);
        limb->parts&=~1u; // only this palm/limb pair was proved separating
        qualified.surfaces[i]=std::move(limb);
        return contact_runtime::clearGripPath(from,to,qualified,&tested,true,false,0,false,0,0,nullptr,&first,true);
    }
    return false;
}

// A never-seeded free hand may already rest inside scenery. If every point of
// its skin stays exactly where it was, that stationary pair produces no new
// crossing. The moving arm and steel must still clear the same surface.
inline bool unchangedOpenPalm(const contact_runtime::Hand &before,const contact_runtime::Hand &after){
    const auto same=[](V a,V b){return a.x==b.x && a.y==b.y && a.z==b.z;};
    if(before.weapons || after.weapons || !before.palmTracked || !after.palmTracked ||
       !same(before.palm,after.palm) || !same(before.wrist,after.wrist) ||
       before.radius!=after.radius || before.shape.count!=after.shape.count ||
       !before.shape.count || before.shape.count>std::size(before.shape.pads))return false;
    for(unsigned i=0;i<before.shape.count;++i){
        const auto &a=before.shape.pads[i],&b=after.shape.pads[i];
        if(!same(a.offset,b.offset) || a.radius!=b.radius || a.parent!=b.parent)return false;
    }
    return true;
}

inline bool measuredStationary(const contact_scene::Scene &scene,size_t index){
    const auto &surface=scene.surfaces[index];
    if(!surface || surface->moving || surface->bodyHistory || scene.motion.size()!=scene.surfaces.size())return false;
    const auto &motion=scene.motion[index];
    const auto zero=[](V v){return v.x==0 && v.y==0 && v.z==0;};
    if(!motion.known || motion.awaitingSecondSample || !zero(motion.translation) || !zero(motion.atOrigin))return false;
    for(const V column:motion.gradient)if(!zero(column))return false;
    return true;
}

inline bool clearSingleGrasp(const contact_runtime::Frame &from,const contact_runtime::Frame &to,
                             const contact_scene::Scene &posed,contact_scene::SweptBounds &bounds,
                             const Hit &face,float precision,bool freeHandSeeded,V &blockedNormal,
                             contact_runtime::GripPathContact *firstHit=nullptr){
    const auto sweep=[&](const contact_scene::Scene &world,bool holderOnly,contact_runtime::GripPathContact *first=nullptr){
        return contact_runtime::clearGripPath(from,to,world,&bounds,true,holderOnly,0,false,0,0,nullptr,first,
                                              false,face.surface,precision) ||
               (face.touching && contact_runtime::clearOnContact(from,to,world,face,&bounds,holderOnly));
    };
    contact_runtime::GripPathContact blocked{};
    if(sweep(posed,false,&blocked))return true;
    if(firstHit)*firstHit=blocked;
    if(blocked.side==to.holder && blocked.part==Part::Weapon && blocked.hit.touching &&
       blocked.hit.kind==Kind::World && unit(blocked.hit.normal))blockedNormal=blocked.hit.normal;
    if(freeHandSeeded || from.support || to.support || to.holder>1 || from.holder!=to.holder ||
       !posed.complete || posed.playerOnly || !posed.retainedMasks.empty() ||
       from.epoch!=to.epoch || posed.epoch!=to.epoch || blocked.side!=1-to.holder || blocked.part!=Part::Hand ||
       !blocked.hit.touching || blocked.hit.kind!=Kind::World || blocked.hit.fraction!=0)return false;
    const unsigned free=1-to.holder;
    if(!unchangedOpenPalm(from.hand[free],to.hand[free]))return false;
    for(size_t i=0;i<posed.surfaces.size();++i){
        const auto &surface=posed.surfaces[i];
        if(!surface || surface->kind!=Kind::World || surface->id!=blocked.hit.surface)continue;
        if(!measuredStationary(posed,i) || !sweep(posed,true))return false;
        auto others=posed;
        others.surfaces.erase(others.surfaces.begin()+i);
        others.motion.erase(others.motion.begin()+i);
        return sweep(others,false);
    }
    return false;
}

} // namespace contact_palm_egress
