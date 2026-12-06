#pragma once
#include "contact_items.h"
#include "wipe.h"

namespace wipe {
// The native 637 hand socket and the separate 592 blade use different local
// frames. Retain the transform from the actually moved joint to the steel,
// then apply its final drawn matrix after collision, recoil and animation.
struct SteelAnchor {
    unsigned long long rig=0;
    long sourceRecenter=-1;
    int root=-1;
    fing::Aff modelFromRoot{};
    Approach approach{};
    // Take all five points from ONE pre-contact palette. The actual correction
    // can prevent the rendered hand from reaching or sliding along the arm.
    void capture(const float *pose,int count,const float *node,int sh,int el,int hand,float units) {
        approach={};
        if(!pose||!node||root<0||root>=count||sh<0||el<0||hand<0||
           sh>=count||el>=count||hand>=count||!(units>0))return;
        const auto actor=fing::fromPose(node);
        auto joint=[&](int j){return fing::mul(actor,fing::fromPose(pose+size_t(j)*16));};
        const auto upper=joint(sh),crook=joint(el),wrist=joint(hand);
        const auto model=fing::mul(joint(root),modelFromRoot);
        float m[16];fing::toPose(model,m);
        const auto a=contact_scene::worldPoint(contact_items::adultSteelGuard,m,{},1.f);
        const auto b=contact_scene::worldPoint(contact_items::adultSteelTip,m,{},1.f);
        const float guard[]={a.x,a.y,a.z},tip[]={b.x,b.y,b.z};
        approach.set(upper.t,crook.t,wrist.t,guard,tip,units*.01f);
    }

    void bind(int joint,const float *placedRoot,const fing::Aff& model){
        fing::Aff inverseRoot;
        root=-1;
        if(fing::inv(fing::fromPose(placedRoot),inverseRoot)){
            modelFromRoot=fing::mul(inverseRoot,model);
            root=joint;
        }
    }
    bool sample(const float *world,int count,float units,float guard[3],float tip[3]) const {
        if(!world || root<0 || root>=count || !std::isfinite(units) || units<=0)return false;
        const auto finalRoot=fing::fromPose(world+(size_t(root)+1)*16);
        float model[16];fing::toPose(fing::mul(finalRoot,modelFromRoot),model);
        const auto g=contact_scene::worldPoint(contact_items::adultSteelGuard,model,{},1.f);
        const auto t=contact_scene::worldPoint(contact_items::adultSteelTip,model,{},1.f);
        // Read the endpoints as actually drawn, including a partially blended
        // matrix. A rigid inverse is unnecessary here. Collapsed/hidden steel
        // or a corrupt palette cannot supply a usable adult blade segment.
        const float metres=contact_constraints::length(contact_constraints::sub(t,g))/units;
        if(!std::isfinite(metres) || metres<.15f || metres>1.6f)return false;
        guard[0]=g.x;guard[1]=g.y;guard[2]=g.z;
        tip[0]=t.x;tip[1]=t.y;tip[2]=t.z;
        return true;
    }
};
}
