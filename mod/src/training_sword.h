#pragma once
#include "native_hand_item.h"

namespace training_sword {
inline bool palmCentre(const native_hand_item::Sample::HandShape &shape,const fing::Hand &hand,float *out) {
    auto point=[&](int joint)->const float*{for(int i=0;i<shape.count;i++)if(shape.joint[i]==joint)return shape.relative[i].t;return nullptr;};
    float sum[3]{};int count=0;
    for(int f=0;f<hand.nf;f++) {
        const auto &c=hand.f[f];if(c.thumb || c.n-c.first<3)continue;
        const float *a=point(c.j[c.first]),*b=point(c.j[c.first+1]),*d=point(c.j[c.first+2]);if(!a||!b||!d)continue;
        float ab[3],ad[3],n[3],x[3],y[3];for(int k=0;k<3;k++){ab[k]=b[k]-a[k];ad[k]=d[k]-a[k];}
        fbik::cross3(ab,ad,n);const float nn=fbik::dot3(n,n);if(!(nn>1e-6f))continue;
        fbik::cross3(n,ab,x);fbik::cross3(ad,n,y);
        for(int k=0;k<3;k++)sum[k]+=a[k]+(fbik::dot3(ad,ad)*x[k]+fbik::dot3(ab,ab)*y[k])/(2*nn);
        ++count;
    }
    if(count<2)return false;
    for(int k=0;k<3;k++){out[k]=sum[k]/count;if(!std::isfinite(out[k]))return false;}return true;
}
inline float seatInPalm(fing::Aff &item,const float *centre,float unitsPerMeter) {
    float axis[3]={item.R[2],item.R[5],item.R[8]},delta[3];if(!fbik::norm3(axis))return -1;
    for(int k=0;k<3;k++)delta[k]=centre[k]-item.t[k];
    const float along=fbik::dot3(delta,axis);
    for(int k=0;k<3;k++)delta[k]-=along*axis[k];
    const float distance=fbik::len3f(delta);
    if(!std::isfinite(distance) || !(unitsPerMeter>0) || distance>unitsPerMeter*.10f)return -1;
    for(int k=0;k<3;k++)item.t[k]+=delta[k];
    return distance;
}
inline bool fitPalms(native_hand_item::Sample &sample,const fing::Hand *hands,float unitsPerMeter,float *shifts=nullptr) {
    if(!sample.valid)return false;
    float centre[3];if(!palmCentre(sample.handShape[1],hands[1],centre))return false;
    auto right=sample.local;const float r=seatInPalm(right,centre,unitsPerMeter);if(r<0)return false;
    sample.local=right;if(shifts)shifts[1]=r;
    if(sample.supportValid) {
        fing::Aff left;
        if(!palmCentre(sample.handShape[0],hands[0],centre) || !fing::inv(sample.support,left))sample.supportValid=false;
        else {const float l=seatInPalm(left,centre,unitsPerMeter);
            if(l<0 || !fing::inv(left,sample.support))sample.supportValid=false;
            else if(shifts)shifts[0]=l;}
    }
    return true;
}
struct GripFit {
    avatar_rig::Owner owner{};
    native_hand_item::Sample::HandShape shape[2];
    fing::Aff right{},left{};
    float shift[2]{};
    bool rightReady=false,leftReady=false;
    // An attack animation can park the helper joint. The learned transform is
    // hand-local. Bind it to this job's actual wrist and never borrow a palette.
    bool bindCurrent(native_hand_item::Sample &sample,avatar_rig::Owner rig,uint32_t frame,
                     const int16_t *parents,const float *pose) const {
        if(!rightReady || !owner.matches(rig) || !pose || !avatar_rig::youngJin(parents,rig.joints) ||
           parents[559]!=553 || parents[617]!=0)return false;
        auto liveWrist=[&](int joint){
            if(!fbik::shownJ(pose,joint))return false;
            const auto wrist=fing::fromPose(pose+joint*16);fing::Aff inverse;
            return native_hand_item::Sample::finite(wrist) && fing::inv(wrist,inverse);
        };
        if(!liveWrist(559))return false;
        sample={};sample.owner=rig;sample.buffer=pose;sample.frame=frame;sample.valid=true;
        sample.supportPoseValid=liveWrist(523);
        return reuse(sample);
    }
    bool reuse(native_hand_item::Sample &sample) const {
        if(!sample.valid || !rightReady || !owner.matches(sample.owner))return false;
        sample.local=right;sample.handShape[1]=shape[1];
        sample.supportValid=leftReady&&sample.supportPoseValid;
        if(sample.supportValid){sample.support=left;sample.handShape[0]=shape[0];}
        return true;
    }
    bool apply(native_hand_item::Sample &sample,const fing::Hand *hands,float unitsPerMeter) {
        if(!sample.valid)return false;
        if(!owner.matches(sample.owner)){*this={};owner=sample.owner;}
        if(!rightReady || !leftReady) {
            auto fit=sample;float moved[2]{};
            if(fitPalms(fit,hands,unitsPerMeter,moved)) {
                if(!rightReady && moved[1]<=unitsPerMeter*.03f){right=fit.local;shape[1]=fit.handShape[1];shift[1]=moved[1];rightReady=true;}
                if(!leftReady && fit.supportValid && moved[0]<=unitsPerMeter*.03f){left=fit.support;shape[0]=fit.handShape[0];shift[0]=moved[0];leftReady=true;}
            }
        }
        // Cache the complete fitted grip AND fingers together. A native attack
        // may open a hand; it must not move a controller-owned blade or change
        // its collision line. Scripted animation bypasses this entire path.
        return reuse(sample);
    }
};
// The saved draw rotation describes the adult SHEATH frame. The displayed
// native sword additionally uses home.R. Transfer that complete item rotation;
// a shortest arc to the approximate rail axis loses its pitch and edge roll.
inline bool acceptedRotation(const fing::Aff &controller,const float *adultRotation,const float *adultHomeRotation,
                             const fing::Aff &childGrip,fing::Aff &hand) {
    fing::Aff saved{},semantic{},inverse,check;
    memcpy(saved.R,adultRotation,sizeof saved.R);memcpy(semantic.R,adultHomeRotation,sizeof semantic.R);
    if(!fing::inv(saved,check) || !fing::inv(semantic,check))return false;
    if(!fing::inv(childGrip,inverse))return false;
    hand=fing::mul(fing::mul(fing::mul(controller,saved),semantic),inverse);
    return native_hand_item::Sample::finite(hand);
}
// Grip pose is the palm's held point, not the wrist. Changing wrist rotation
// without recomputing translation moves a small hand off the real controller.
inline bool anchorPalm(fing::Aff &hand,const float *centre,const float *grip) {
    for(int k=0;k<3;k++) {
        hand.t[k]=grip[k]-(hand.R[k*3]*centre[0]+hand.R[k*3+1]*centre[1]+hand.R[k*3+2]*centre[2]);
    }
    return native_hand_item::Sample::finite(hand);
}
inline void palmPoint(const fing::Aff &hand,const float *local,float *out) {
    for(unsigned i=0;i<3;++i)out[i]=hand.t[i]+(local?fbik::dot3(hand.R+i*3,local):0.f);
}
// GoT controller axes are forward, left and up. OpenXR grip axes are right,
// up and back. The item's fitted +Z points along the wooden blade.
inline bool controllerBlade(const fing::Aff &controller,const fing::Aff &item,float *xr) {
    fing::Aff inverse;if(!fing::inv(controller,inverse))return false;
    const auto local=fing::mul(inverse,item);
    xr[0]=-local.R[5];xr[1]=local.R[8];xr[2]=-local.R[2];
    return native_hand_item::Sample::finite(local)&&fbik::norm3(xr);
}
// The support hand may catch the available length of the wooden handle. Both
// endpoints are the fitted palms of this child rig. Preserve the native
// support socket when only that point is known.
inline bool withinSupportGrip(const float *left,const float *socket,const float *right,float unitsPerCm) {
    if(!(unitsPerCm>0) || !std::isfinite(unitsPerCm))return false;
    const float radius=12.f*unitsPerCm;
    if(fing::dist(left,socket)<radius)return true;
    if(!right)return false;
    float handle[3],offset[3];
    for(int i=0;i<3;++i){handle[i]=socket[i]-right[i];offset[i]=left[i]-right[i];}
    const float length=fbik::len3f(handle);
    if(!(length>=4.f*unitsPerCm && length<=30.f*unitsPerCm) || !fbik::norm3(handle))return false;
    const float along=fbik::dot3(handle,offset);
    if(!(along>=4.f*unitsPerCm && along<=length))return false;
    for(int i=0;i<3;++i)offset[i]-=along*handle[i];
    return fbik::len3f(offset)<radius;
}
// The right hand owns the weapon. The left hand supplies a soft steering
// direction; it never moves the right wrist or feeds the rendered grip back.
inline fing::Aff steer(const fing::Aff &right,const fing::Aff &grip,const fing::Aff &support,
                       const float *left,float weight,float strength,const float *leftPalm=nullptr,const float *rightPalm=nullptr) {
    const auto expected=fing::mul(fing::mul(right,grip),support);
    float a[3],b[3],socket[3],pivot[3];palmPoint(expected,leftPalm,socket);palmPoint(right,rightPalm,pivot);
    for(int k=0;k<3;k++){a[k]=socket[k]-pivot[k];b[k]=left[k]-pivot[k];}
    const float expectedDistance=fbik::len3f(a),distance=fbik::len3f(b);
    if(!std::isfinite(weight)||!std::isfinite(strength)||!std::isfinite(expectedDistance)||
       !std::isfinite(distance)||weight<=0 || strength<=0 || !fbik::norm3(a) || !fbik::norm3(b))return right;
    const float alignment=fmaxf(-1.f,fminf(1.f,fbik::dot3(a,b)));
    // Secondary steering is underdetermined at coincident or opposite hands.
    // Fade only those degenerate targets, before the shortest-arc axis can flip.
    // Normal hilt directions (within 120 degrees and half hilt spacing) retain
    // exactly the existing steering. This never changes the primary wrist.
    const auto smooth=[](float x){x=fmaxf(0.f,fminf(1.f,x));return x*x*(3-2*x);};
    const float confidence=smooth(2*(1+alignment))*smooth(2*distance/expectedDistance);
    const float angle=acosf(alignment);
    const float limited=angle<=.96f?angle:.96f+(1.57f-.96f)*(1-expf(-(angle-.96f)/(1.57f-.96f)));
    const auto delta=fbik::scaled(fbik::arc(a,b),angle>1e-4f?limited/angle*fminf(1.f,weight)*fminf(1.f,strength)*confidence:0);
    fing::Aff rotation{};memcpy(rotation.R,delta.m,sizeof rotation.R);
    auto out=fing::mul(rotation,right);memcpy(out.t,right.t,sizeof out.t);
    if(rightPalm&&!anchorPalm(out,rightPalm,pivot))return right;
    return out;
}
// Gameplay ownership is independent of grip and tracking. A lost controller
// pauses contact sampling; it cannot invent a sheath action for this weapon.
inline bool held(int rig, uint64_t epoch, uint64_t equippedEpoch,
                 bool enabled, bool gameplay, bool scripted) {
    return rig==634 && epoch && epoch==equippedEpoch && enabled && gameplay && !scripted;
}

// A native local attachment, never a previous rendered world position. Use it
// with this tick's raw hand target so locomotion/IK lag cannot create a swing.
struct Guide {
    avatar_rig::Owner owner{};
    fing::Aff local{};
    fing::Aff support{};
    bool supportValid=false;
    float finger[3]{}, thumb[3]{};
    float palm[2][3]{},handFinger[2][3]{},handThumb[2][3]{};
    bool palmValid[2]{};
    uint64_t at=0;
    bool valid=false, fitted=false;
    bool available(avatar_rig::Owner current,uint64_t now,uint64_t maxAge=200) const {
        return valid && owner.matches(current) && now>=at && (fitted || now-at<=maxAge);
    }
    bool capture(const native_hand_item::Sample &sample, const fbik::Arm &arm, uint64_t now) {
        *this={};
        if(!sample.valid || sample.owner.joints!=634 || arm.hand!=559 || !arm.frame)return false;
        owner=sample.owner;local=sample.local;support=sample.support;supportValid=sample.supportValid;at=now;
        memcpy(finger,arm.fl,sizeof finger);memcpy(thumb,arm.tl,sizeof thumb);
        valid=fbik::norm3(finger) && fbik::norm3(thumb);return valid;
    }
    bool world(avatar_rig::Owner current,uint64_t now,const float *position,
               const float *forward,const float *up,fing::Aff &item,
               const float *left=nullptr,float weight=0,float strength=.5f,uint64_t maxAge=200) const {
        if(!available(current,now,maxAge))return false;
        float f[3],t[3],cross[3];memcpy(f,forward,sizeof f);memcpy(t,up,sizeof t);
        if(!fbik::norm3(f)||!fbik::norm3(t))return false;
        fbik::cross3(f,t,cross);if(!fbik::norm3(cross))return false;
        const auto r=fbik::frameTo(finger,thumb,f,t);
        fing::Aff hand;memcpy(hand.R,r.m,sizeof hand.R);memcpy(hand.t,position,sizeof hand.t);
        if(left && supportValid)hand=steer(hand,local,support,left,weight,strength,
            palmValid[0]?palm[0]:nullptr,palmValid[1]?palm[1]:nullptr);
        item=fing::mul(hand,local);
        return native_hand_item::Sample::finite(hand) && native_hand_item::Sample::finite(item);
    }
};
}
