#pragma once
#include "contact_runtime.h"
#include <limits>

// Adapted from TsushimaVR BladeReach.h (Rays, Nearest) and MeleePhysics.cpp
// (ClosestOnSegment), 9ddd89e7c23edc17d029be7d778239dab74da671, and
// Cyberpunk VR cvr-physhands/blade.rs (BladeAttachment::wrist),
// 6347b27564da13a8d14002426c177dc8d2e07a54. License below.
namespace contact_blade_anchor {
using namespace contact_constraints;
struct Station {unsigned piece=0;float along=0,rail=0;bool arc=false;};
inline V point(const contact_runtime::Capsule &p,float along,float rail){
    return add(add(p.a,mul(sub(p.b,p.a),along)),mul(p.halfWidth,rail));
}
struct MaterialPose {
    const contact_runtime::BladeTurn &turn;
    fbik::Rot rotation;
    V startWrist,endWrist,pivot;
    float fraction;
    MaterialPose(const contact_runtime::BladeTurn &motion,V start,V end,float t)
        :turn(motion),rotation(fbik::scaled(motion.rotation,t)),startWrist(start),endWrist(end),
         pivot(add(start,mul(sub(end,start),t))),fraction(t){}
    V vector(V from,V to,bool arc)const{
        if(!arc)return add(from,mul(sub(to,from),fraction));
        return add(contact_runtime::BladeTurn::rotate(rotation,from),
                   mul(sub(to,contact_runtime::BladeTurn::rotate(turn.rotation,from)),fraction));
    }
    V at(V from,V to,bool arc)const{
        if(!arc)return add(from,mul(sub(to,from),fraction));
        return add(pivot,vector(sub(from,startWrist),sub(to,endWrist),true));
    }
};
// Cyberpunk VR cvr-physhands/src/blade_mesh_cut.rs::closest_surface_point
// (6347b27564da13a8d14002426c177dc8d2e07a54) projects onto the actual face
// and checks its boundary. A GoT strip has four edges and material coordinates
// along the section and across its calibrated half width.
inline bool nearest(const contact_runtime::Hand &old,const contact_runtime::Hand &now,
                    const Hit &hit,Station &out){
    if(!hit.touching||!finite(hit.point)||!std::isfinite(hit.fraction)||hit.fraction<0||hit.fraction>1||
       !old.valid||!now.valid||!old.item||old.item!=now.item||!old.weapons||old.weapons!=now.weapons||old.weapons>8)return false;
    const contact_runtime::BladeTurn turn(old,now);
    const MaterialPose pose(turn,old.wrist,now.wrist,hit.fraction);
    float least=std::numeric_limits<float>::max();bool found=false;
    for(unsigned i=0;i<old.weapons;++i){
        const auto &a=old.weapon[i],&b=now.weapon[i];
        if(a.gripHardware!=b.gripHardware)return false;
        for(unsigned path=0;path<(turn.slices>1?2u:1u);++path){
            const bool arc=path!=0;
            const V from=pose.at(a.a,b.a,arc),line=pose.vector(sub(a.b,a.a),sub(b.b,b.a),arc);
            const V rel=sub(hit.point,from);
            const double xx=contact_geometry::preciseDot(line,line);
            if(!std::isfinite(xx)||xx<1e-8)continue;
            const auto consider=[&](float along,float rail,V width){
                const V delta=sub(add(mul(line,along),mul(width,rail)),rel);
                const float d=dot(delta,delta);
                if(d<least){least=d;out={i,along,rail,arc};found=true;}
            };
            const double qx=contact_geometry::preciseDot(rel,line);
            const V width=pose.vector(a.halfWidth,b.halfWidth,arc);
            const double yy=contact_geometry::preciseDot(width,width);
            if(yy<1e-12){consider(float(std::clamp(qx/xx,0.,1.)),0,{});continue;}
            const double xy=contact_geometry::preciseDot(line,width),qy=contact_geometry::preciseDot(rel,width);
            const double determinant=xx*yy-xy*xy;
            if(determinant>xx*yy*1e-8){
                const double u=(qx*yy-qy*xy)/determinant,v=(qy*xx-qx*xy)/determinant;
                if(u>=0&&u<=1&&v>=-1&&v<=1){
                    const float rail=std::fabs(v)>1.-1e-6?std::copysign(1.f,float(v)):float(v);
                    consider(float(u),rail,width);continue;
                }
            }
            // Outside the face, the nearest material is on a signed rail or
            // on the finite end across its width. A degenerate strip uses
            // the same four bounded segments.
            for(float rail:{-1.f,1.f})consider(float(std::clamp((qx-rail*xy)/xx,0.,1.)),rail,width);
            for(float along:{0.f,1.f})consider(along,float(std::clamp((qy-along*xy)/yy,-1.,1.)),width);
        }
    }
    return found;
}
// The blade's material point is bound to the current hand pose. Inverting that
// attachment gives the wrist to draw once the contact moves or the blade pivots.
inline bool wrist(const contact_runtime::Hand &old,const contact_runtime::Hand &now,
                  const Hit &hit,const fbik::Rot &turn,bool slide,V &anchor){
    Station s;
    if(!nearest(old,now,hit,s))return false;
    const V prior=point(old.weapon[s.piece],s.along,s.rail);
    const V requested=point(now.weapon[s.piece],s.along,s.rail);
    V goal=prior;
    if(slide){
        const V move=sub(requested,prior);
        goal=add(prior,sub(move,mul(hit.normal,std::min(0.f,dot(move,hit.normal)))));
    }
    anchor=sub(goal,contact_runtime::BladeTurn::rotate(turn,sub(requested,now.wrist)));
    return finite(anchor);
}

// A finite edge can permit the tracked blade to withdraw along its own axis.
// Preserve that outward component when rotating the entire grip is still blocked.
inline bool slideBack(const contact_runtime::Hand &old,const contact_runtime::Hand &now,
                      const Hit &hit,fbik::Rot &turn,V &wrist){
    Station s;
    if(!nearest(old,now,hit,s)||old.weapon[s.piece].gripHardware)return false;
    const V a=point(old.weapon[s.piece],s.along,s.rail),b=point(now.weapon[s.piece],s.along,s.rail);
    V axis;
    if(!contact_geometry::normal(sub(a,old.wrist),axis))return false;
    const V move=mul(axis,std::min(0.f,dot(sub(b,a),axis)));
    if(dot(move,hit.normal)<.0015f)return false;
    turn=contact_runtime::BladeTurn(now,old).rotation;
    wrist=sub(add(a,move),contact_runtime::BladeTurn::rotate(turn,sub(b,now.wrist)));
    return finite(wrist);
}
// Project all measured sword pieces against a contacted face while preserving
// the hilt's orientation. Only the final swept and rig checks can commit this.
inline float faceGap(const contact_runtime::Hand &hand,const Hit &hit){
    float gap=std::numeric_limits<float>::max();
    for(unsigned i=0;i<hand.weapons;++i){
        const auto &p=hand.weapon[i];
        const float skin=p.radius+std::fabs(dot(p.halfWidth,hit.normal));
        gap=std::min({gap,dot(sub(p.a,hit.point),hit.normal)-skin,dot(sub(p.b,hit.point),hit.normal)-skin});
    }
    return gap;
}
inline bool constrainWrist(const contact_runtime::Hand &hand,const fbik::Rot &turn,const Hit &hit,V &wrist){
    if(!hand.valid||!hand.weapons||hand.weapons>8||!hit.touching||!unit(hit.normal))return false;
    float push=0;
    for(unsigned i=0;i<hand.weapons;++i){
        const auto &piece=hand.weapon[i];
        const V width=contact_runtime::BladeTurn::rotate(turn,piece.halfWidth);
        const float skin=piece.radius+std::fabs(dot(width,hit.normal))+.0015f;
        for(const V p:{piece.a,piece.b}){
            const V end=add(wrist,contact_runtime::BladeTurn::rotate(turn,sub(p,hand.wrist)));
            push=std::max(push,skin-dot(sub(end,hit.point),hit.normal));
        }
    }
    wrist=add(wrist,mul(hit.normal,push));return finite(wrist);
}
// Move the actual grip as far as the continuous sweep permits. Starting from
// the prior visible blade avoids stopping a fast swing in empty space.
inline bool stepToContact(const contact_runtime::Hand &old,const contact_runtime::Hand &now,
                          const Hit &hit,fbik::Rot &turn,V &wrist){
    Station station;
    if(!nearest(old,now,hit,station))return false;
    const contact_runtime::BladeTurn motion(old,now);
    const float travel=length(sub(now.wrist,old.wrist))+motion.angle*motion.reach;
    if(travel<=.0015f||hit.fraction*travel<=.0015f)return false;
    // Leave room for the swept-panel skin and the curved subdivision error.
    const float t=hit.fraction-.0015f/travel;
    const V start=point(old.weapon[station.piece],station.along,station.rail);
    const V finish=point(now.weapon[station.piece],station.along,station.rail);
    const auto at=MaterialPose(motion,old.wrist,now.wrist,t);
    turn=fbik::scaled(contact_runtime::BladeTurn(now,old).rotation,1-t);
    wrist=sub(at.at(start,finish,true),contact_runtime::BladeTurn::rotate(turn,sub(finish,now.wrist)));
    return finite(wrist);
}

// Recovery can be the only path to see an angular hit. Bind feedback to the same
// blade station, and use separate tracked and displayed histories: the controller
// drives impact, while a retained blade has zero scrape speed.
inline contact_feedback::Contact feedback(const contact_runtime::Frame &priorTracked,
                                         const contact_runtime::Frame &priorShown,
                                         const contact_runtime::Frame &tracked,
                                         const contact_runtime::Frame &shown,const Hit &hit){
    contact_feedback::Contact contact{hit.surface,{},hit.surfaceVelocity,hit.normal,false,false};
    contact.shownSlide=0;contact.sound=hit.sound;contact.position=hit.point;
    if(tracked.holder>1||priorTracked.holder!=tracked.holder||priorShown.holder!=tracked.holder||
       shown.holder!=tracked.holder||!tracked.epoch||priorTracked.epoch!=tracked.epoch||
       priorShown.epoch!=tracked.epoch||shown.epoch!=tracked.epoch||priorShown.time<priorTracked.time||
       priorShown.time>tracked.time||
       shown.time!=tracked.time||tracked.time<=priorTracked.time||
       tracked.time-priorTracked.time>250000000ull||!hit.motionKnown)return contact;
    const unsigned h=tracked.holder;
    const auto &start=priorTracked.hand[h],&end=tracked.hand[h];
    const auto &old=priorShown.hand[h],&now=shown.hand[h];
    Station s;
    if(!nearest(old,end,hit,s)||!start.valid||!now.valid||start.item!=end.item||now.item!=end.item||
       start.weapons!=end.weapons||now.weapons!=end.weapons)return contact;
    const auto station=[&](const contact_runtime::Hand &hand){
        return point(hand.weapon[s.piece],s.along,s.rail);
    };
    const float dt=float(tracked.time-priorTracked.time)*1e-9f;
    const V trackedFrom=station(start),trackedTo=station(end);
    const contact_runtime::BladeTurn motion(start,end);
    if(s.arc&&motion.slices>1){
        const unsigned slice=std::min(motion.slices-1,unsigned(hit.fraction*motion.slices));
        const float t0=float(slice)/motion.slices,t1=float(slice+1)/motion.slices;
        const V a=MaterialPose(motion,start.wrist,end.wrist,t0).at(trackedFrom,trackedTo,true);
        const V b=MaterialPose(motion,start.wrist,end.wrist,t1).at(trackedFrom,trackedTo,true);
        contact.velocity=mul(sub(b,a),1.f/((t1-t0)*dt));
    }else contact.velocity=mul(sub(trackedTo,trackedFrom),1.f/dt);
    contact.motionKnown=finite(contact.velocity);
    if(!contact.motionKnown||shown.time==priorShown.time)return contact;
    auto movement=contact;
    movement.shownSlide=-1;
    const float requested=contact_feedback::slidingSpeed(movement);
    // A copied palette can advance the displayed blade between physical input
    // samples. Actual sliding uses that shorter interval; impact uses tracking.
    const float displayDt=float(shown.time-priorShown.time)*1e-9f;
    movement.velocity=mul(sub(station(now),station(old)),1.f/displayDt);
    contact.shownSlide=std::min(requested,contact_feedback::slidingSpeed(movement));
    return contact;
}
} // namespace contact_blade_anchor

/*
MIT License

Copyright (c) 2026 endynamoo
Copyright (c) 2026 dariulone

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
