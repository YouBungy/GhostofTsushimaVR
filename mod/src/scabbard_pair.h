#pragma once
#include "scabbard_contact.h"
#include "scabbard_mount.h"
#include "scabbard_contact_id.h"

// Independent sword and carried casing occupy different hands. The drawing
// rail owns contact while the sword is seated; these shapes are for free steel.
namespace scabbard_pair {
using namespace scabbard_contact;
// A pad/strip is a capsule. Two owned endpoint observations determine its
// translation and tilt. Rotation around its own axis leaves its shape unchanged.
inline contact_motion::Sample stripMotion(V a,V b,V oldA,V oldB,uint64_t elapsed){
    if(elapsed<1000000ull||elapsed>100000000ull)return {};
    const float rate=1e9f/float(elapsed);
    const V center=mul(add(a,b),.5f),oldCenter=mul(add(oldA,oldB),.5f);
    contact_motion::Sample motion;
    motion.atOrigin=mul(sub(center,oldCenter),rate);motion.origin=center;
    if(!finite(motion.atOrigin)||length(motion.atOrigin)>40.f)return {};
    if(length(sub(a,b))>.00001f || length(sub(oldA,oldB))>.00001f){
        for(unsigned i=0;i<3;++i){
            V unit{};unit[i]=1;V oldPoint{};
            if(!contact_motion::capsulePoint(a,b,oldA,oldB,add(center,unit),oldPoint))return {};
            motion.gradient[i]=mul(sub(unit,sub(oldPoint,oldCenter)),rate);
        }
    }
    motion.known=true;return motion;
}
inline void appendStrip(contact_scene::Scene& scene,V a,V b,float radius,uint64_t id,
                        uint64_t now,const contact_scene::Scene* old,unsigned parts=2,unsigned owner=0,
                        contact_material::Kind sound=contact_material::Kind::Metal,bool sweepHistory=true){
    auto s=std::make_shared<contact_scene::Surface>();
    s->id=id;s->form=contact_scene::Form::Capsule;s->kind=Kind::Player;s->parts=parts;
    s->attachedHandMask=owner;s->sound=sound;
    s->a=sub(a,scene.origin);s->b=sub(b,scene.origin);s->radius=radius;s->bodyTime=now;
    auto motion=contact_motion::Sample::firstObservation();
    if(old&&old->epoch==scene.epoch){
        for(const auto& prev:old->surfaces)if(prev&&prev->id==id){
            if(prev->bodyTime&&now>prev->bodyTime&&now-prev->bodyTime<=100000000ull){
                const auto change=sub(old->origin,scene.origin);
                s->bodyHistory=sweepHistory;s->bodyPreviousTime=prev->bodyTime;
                s->bodyPreviousA=add(prev->a,change);s->bodyPreviousB=add(prev->b,change);s->bodyPreviousRadius=prev->radius;
                if(std::fabs(prev->radius-radius)<.00001f)
                    motion=stripMotion(s->a,s->b,s->bodyPreviousA,s->bodyPreviousB,now-prev->bodyTime);
            }
            break;
        }
    }
    if(!scene.motion.empty())scene.motion.push_back(motion);
    scene.surfaces.push_back(std::move(s));
}
inline void addCasing(contact_scene::Scene& scene,const Pose& p,float lengthBlade,uint64_t serial,
                      uint64_t now,const contact_scene::Scene* old=nullptr,unsigned parts=2){
    const auto wide=cross(p.side,p.out);auto id=casingId(serial);
    casing(p,lengthBlade,[&](V a,V b,float width,float radius,float,bool){
        for(int strip=-1;strip<=1;++strip){
            const auto offset=add(p.guard,mul(wide,width*strip));
            appendStrip(scene,add(a,offset),add(b,offset),radius,id++,now,old,parts,1,contact_material::Kind::Wood);
        }
        return true;
    });
}
inline bool poseAtMouth(const fing::Aff& mouth,const float axisL[3],float guard,float units,Pose& p){
    float axis[3];
    for(int i=0;i<3;++i)axis[i]=mouth.R[i*3]*axisL[0]+mouth.R[i*3+1]*axisL[1]+mouth.R[i*3+2]*axisL[2];
    return scabbard_mount::railPose(mouth,axis,guard*.01f*units,units,p);
}
// Make the previous displayed blade available to the input-side casing sweep.
// Its coordinates must match the input rail even when the render body is rebased.
inline void addSteel(contact_scene::Scene& scene,const contact_runtime::Hand& hand,const Pose& visual,
                     const Pose& input,uint64_t serial,uint64_t now,const contact_scene::Scene* old=nullptr){
    const auto rot=fbik::frameTo(&visual.out.x,&visual.side.x,&input.out.x,&input.side.x);
    auto point=[&](V p){return add(input.guard,contact_runtime::BladeTurn::rotate(rot,sub(p,visual.guard)));};
    auto id=casingId(serial)+32;
    for(unsigned i=0;i<hand.weapons;++i){
        const auto& panel=hand.weapon[i];
        // Once drawn, the hilt and guard are separate from the case too.
        const int outer=length(panel.halfWidth)>.0001f?1:0;
        for(int strip=-outer;strip<=outer;++strip){
            const auto shift=mul(panel.halfWidth,float(strip));
            appendStrip(scene,point(add(panel.a,shift)),point(add(panel.b,shift)),panel.radius,id++,now,old,2,0,contact_material::Kind::Metal,false);
        }
    }
}
// The carrier's grip and an active draw share the native rail. Only the
// free right palm and its posed finger pads are independent obstacles.
inline void addFreeHand(contact_scene::Scene& scene,const contact_runtime::Hand& hand,const Pose& visual,
                        const Pose& input,uint64_t serial,uint64_t now,const contact_scene::Scene* old=nullptr){
    if(!hand.valid||!hand.palmTracked||hand.fixedGrip)return;
    const Path transform(visual,input);
    auto point=[&](V p){return add(input.guard,contact_runtime::BladeTurn::rotate(transform.rotation,sub(p,visual.guard)));};
    auto id=casingId(serial)+128;
    for(unsigned i=0;i<hand.shape.count;++i){
        const auto& pad=hand.shape.pads[i];
        const V tip=point(add(hand.palm,pad.offset));
        const V base=pad.parent>=0&&unsigned(pad.parent)<i?point(add(hand.palm,hand.shape.pads[pad.parent].offset)):tip;
        appendStrip(scene,base,tip,pad.radius,id++,now,old,2,2,contact_material::Kind::None,false);
    }
    if(!hand.shape.count&&hand.radius>0)
        appendStrip(scene,point(hand.palm),point(hand.palm),hand.radius,id,now,old,2,2,contact_material::Kind::None,false);
}
} // namespace scabbard_pair
