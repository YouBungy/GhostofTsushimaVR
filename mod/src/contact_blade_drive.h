#pragma once
#include "contact_blade_anchor.h"

// Adapted from endynamoo/tsushimavr src/game/BladeTouch.h::Solve at
// faf12e0856ec5184c0d1ce94577c0ebcea1a8917 and dariulone/cyberpunk-vr-port
// rust/crates/cvr-physhands/src/blade.rs::RailTravel and BladeAttachment
// at 6347b27564da13a8d14002426c177dc8d2e07a54. Their MIT notices follow.
namespace contact_blade_drive {
using namespace contact_constraints;
using contact_runtime::BladeTurn;
using contact_runtime::Frame;
using contact_runtime::Hand;
using contact_blade_anchor::Station;

inline fbik::Rot compose(const fbik::Rot &after,const fbik::Rot &before){
    fbik::Rot result;
    for(unsigned col=0;col<3;++col){
        const V axis{before.m[col],before.m[3+col],before.m[6+col]};
        const V out=BladeTurn::rotate(after,axis);
        result.m[col]=out.x;result.m[3+col]=out.y;result.m[6+col]=out.z;
    }
    return result;
}

inline V material(const Hand &hand,const Station &station){
    return contact_blade_anchor::point(hand.weapon[station.piece],station.along,station.rail);
}

inline Hand place(const Hand &source,const fbik::Rot &turn,V wrist){
    Hand out=source;out.wrist=wrist;
    const auto point=[&](V p){return add(wrist,BladeTurn::rotate(turn,sub(p,source.wrist)));};
    for(unsigned i=0;i<out.weapons;++i){
        auto &piece=out.weapon[i];
        piece.a=point(piece.a);piece.b=point(piece.b);piece.halfWidth=BladeTurn::rotate(turn,piece.halfWidth);
    }
    return out;
}

// Find the shortest translation along a candidate slide that brings every
// point of the rigid blade within the requested distance of its tracked pose.
inline bool returnAlong(const Hand &candidate,const Hand &target,V direction,float limit,
                        float error,float &distance){
    if(!unit(direction)||!std::isfinite(limit)||limit<0||!std::isfinite(error)||error<0||
       candidate.weapons!=target.weapons||!candidate.weapons||candidate.weapons>8)return false;
    const float directionLength2=dot(direction,direction);
    float first=0.f,last=limit;
    const auto constrain=[&](V difference){
        if(!finite(difference))return false;
        const float along=dot(difference,direction)/directionLength2;
        const V perpendicular=sub(difference,mul(direction,along));
        const float half2=error*error-dot(perpendicular,perpendicular);
        if(half2<0.f)return false;
        const float half=std::sqrt(half2/directionLength2);
        first=std::max(first,-along-half);
        last=std::min(last,-along+half);
        return first<=last;
    };
    if(!constrain(sub(candidate.wrist,target.wrist)))return false;
    for(unsigned part=0;part<candidate.weapons;++part){
        const auto &a=candidate.weapon[part],&b=target.weapon[part];
        const V width=sub(a.halfWidth,b.halfWidth);
        for(V delta:{sub(a.a,b.a),sub(a.b,b.b)}){
            if(!constrain(add(delta,width))||!constrain(sub(delta,width)))return false;
        }
    }
    distance=first;
    return true;
}


inline bool handOnHilt(const Frame &frame){
    if(frame.support||!frame.hands||frame.holder>1)return false;
    const auto &sword=frame.hand[frame.holder],&off=frame.hand[1-frame.holder];
    if(frame.gripTaken[1-frame.holder])return true;
    if(!sword.valid||!off.valid||sword.weapons>8||off.shape.count>std::size(off.shape.pads))return false;
    for(unsigned i=0;i<sword.weapons;++i){
        const auto &hilt=sword.weapon[i];
        if(!hilt.gripHardware)continue;
        const auto touchesHilt=[&](V point,float radius){
            contact_geometry::Touch contact;
            return contact_geometry::roundedPanel(point,point,radius+.0015f,hilt.a,hilt.b,hilt.halfWidth,hilt.radius,contact)==contact_geometry::Status::Hit;
        };
        if(touchesHilt(off.palm,off.radius))return true;
        for(unsigned k=0;k<off.shape.count;++k){
            const auto &pad=off.shape.pads[k];
            if(touchesHilt(add(off.palm,pad.offset),pad.radius))return true;
        }
    }
    return false;
}

// A constraint attaches to material on the displayed blade. A nearby plane in
// another scene, another grip, or around a corner needs a new attachment.
struct Binding {
    uint64_t epoch=0,item=0,surface=0,sample=0;
    unsigned holder=0;
    bool support=false;
    V at{},normal{};
    Station station{};
    bool matches(const Frame &raw,const Hit &face)const{
        return sample&&raw.holder==holder&&raw.support==support&&raw.epoch==epoch&&
            raw.hand[holder].item==item&&station.piece<raw.hand[holder].weapons&&
            face.touching&&face.kind==Kind::World&&face.surface==surface&&
            dot(normal,face.normal)>.995f&&std::fabs(dot(sub(face.point,at),normal))<.004f;
    }
    void publish(const Frame &raw,const Frame &shown,const Hit &face){
        if(!raw.playerBlade||raw.holder>1||shown.holder!=raw.holder||raw.epoch!=shown.epoch||
           !face.touching||face.kind!=Kind::World||!face.surface||!unit(face.normal)||
           !finite(face.point)||dot(face.surfaceVelocity,face.surfaceVelocity)>1e-6f){
            *this={};return;
        }
        const auto &hand=shown.hand[raw.holder];
        if(!hand.valid||!hand.item||!hand.weapons||hand.weapons>8||
           raw.hand[raw.holder].item!=hand.item||raw.hand[raw.holder].weapons!=hand.weapons){
            *this={};return;
        }
        const auto touching=[&](const Station &s){
            const auto &piece=hand.weapon[s.piece];
            return std::fabs(dot(sub(material(hand,s),face.point),face.normal)-piece.radius)<.012f;
        };
        if(!matches(raw,face)||!touching(station)){
            if(!contact_blade_anchor::nearest(hand,hand,face,station)||!touching(station)){
                *this={};return;
            }
        }
        epoch=raw.epoch;item=hand.item;holder=raw.holder;support=raw.support;surface=face.surface;
        at=face.point;normal=face.normal;sample=raw.time;
    }
    // Start at the material that was actually drawn. Feed only the controller's
    // new travel along the contacted surface into the bound station. A contact
    // with an anchored body has one free rail upstream. A flat wall has two.
    bool target(const Frame &priorRaw,const Frame &priorShown,const Frame &raw,const Hit &face,
                fbik::Rot &rotation,V &wrist)const{
        if(!matches(raw,face)||sample!=priorRaw.time||raw.time<=sample||raw.time-sample>100000000ull||
           priorRaw.holder!=holder||priorShown.holder!=holder||priorShown.epoch!=epoch||
           priorRaw.epoch!=epoch||priorShown.support!=support||priorRaw.support!=support||
           !finite(face.surfaceVelocity)||dot(face.surfaceVelocity,face.surfaceVelocity)>1e-6f)return false;
        const auto &before=priorRaw.hand[holder],&shown=priorShown.hand[holder],&now=raw.hand[holder];
        if(!before.valid||!shown.valid||!now.valid||before.item!=item||shown.item!=item||
           before.weapons!=now.weapons||shown.weapons!=now.weapons)return false;
        const V wanted=material(now,station),step=sub(wanted,material(before,station));
        const float normalTravel=dot(step,face.normal);
        if(normalTravel>.001f)return false;
        const V slide=sub(step,mul(face.normal,normalTravel));
        // The free rail drives a slide. A stroke aimed predominantly into the
        // obstruction belongs to the existing rigid impact and reach solve.
        if(-normalTravel>length(slide)+.0015f)return false;
        const V goal=add(material(shown,station),slide);
        rotation=compose(BladeTurn(before,now).rotation,BladeTurn(now,shown).rotation);
        wrist=sub(goal,BladeTurn::rotate(rotation,sub(wanted,now.wrist)));
        return finite(wrist);
    }
};

// Project the rounded panels and grip hardware of one rigid item. Each active
// material point can yield by moving the wrist, turning about it, or both.
// The source's 30 cm turn length and 0.01 cm tolerance are converted to metres.
inline bool project(const Hand &hand,const Hit &face,fbik::Rot &rotation,V &wrist){
    if(!hand.valid||!hand.item||!hand.weapons||hand.weapons>8||!face.touching||face.kind!=Kind::World||
       !unit(face.normal)||!finite(face.point)||!finite(wrist))return false;
    for(unsigned i=0;i<hand.weapons;++i){
        const auto &p=hand.weapon[i];
        if(!finite(p.a)||!finite(p.b)||!finite(p.halfWidth)||!std::isfinite(p.radius)||p.radius<=0)return false;
    }
    for(float entry:rotation.m)if(!std::isfinite(entry))return false;
    constexpr float turnLength=.30f,share=1.f/(turnLength*turnLength);
    for(unsigned round=0;round<16;++round){
        float worst=0;
        for(unsigned part=0;part<hand.weapons;++part){
            const auto &piece=hand.weapon[part];
            for(V end:{piece.a,piece.b}){
                const V across=BladeTurn::rotate(rotation,piece.halfWidth);
                const float rail=dot(across,face.normal)>0?-1.f:1.f;
                const V rel=BladeTurn::rotate(rotation,sub(add(end,mul(piece.halfWidth,rail)),hand.wrist));
                const float depth=piece.radius+.0015f-dot(add(sub(wrist,face.point),rel),face.normal);
                if(depth<=0)continue;
                worst=std::max(worst,depth);
                const V lever=contact_geometry::cross(rel,face.normal);
                const float lever2=dot(lever,lever);
                const float amount=depth/(1.f+share*lever2);
                wrist=add(wrist,mul(face.normal,amount));
                if(lever2>1e-12f){
                    const float arm=std::sqrt(lever2);
                    const V axis=mul(lever,1.f/arm);
                    rotation=compose(fbik::axisAngle(&axis.x,arm*amount*share),rotation);
                }
            }
        }
        if(worst<.0001f)break;
    }
    return finite(wrist);
}
// A remembered plane can extend beyond a finite prop. Confirm that the steel
// would reach the same observed native face along its current surface normal.
inline bool wallAhead(const Frame &sample,const contact_scene::Scene &scene,const Hit &face,
                      contact_scene::SweptBounds *tested){
    if(!sample.playerBlade||sample.holder>1||sample.time<=1||!face.touching||face.kind!=Kind::World||
       !face.surface||!unit(face.normal)||!finite(face.point))return false;
    const auto &hand=sample.hand[sample.holder];
    if(!hand.valid||!hand.weapons||hand.weapons>8)return false;
    const float gap=contact_blade_anchor::faceGap(hand,face);
    if(!std::isfinite(gap)||gap<-.001f)return false;
    auto from=sample,to=sample;from.time=sample.time-1;
    contact_runtime::translateDrawn(from.hand[sample.holder],mul(face.normal,.004f));
    contact_runtime::translateDrawn(to.hand[sample.holder],mul(face.normal,-(std::max(0.f,gap)+.004f)));
    Hit hit;
    if(!contact_runtime::firstWorldStop(from,to,scene,tested,hit)||hit.surface!=face.surface||
       dot(hit.normal,face.normal)<.995f)return false;
    Station station;
    return contact_blade_anchor::nearest(from.hand[sample.holder],to.hand[sample.holder],hit,station)&&
        !hand.weapon[station.piece].gripHardware;
}

} // namespace contact_blade_drive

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
