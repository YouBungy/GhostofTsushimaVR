#pragma once
#include <initializer_list>
#include "avatar_rig.h"
#include "fingers.h"
#include "pose_blend.h"

namespace native_hand_item {
// Young Jin's root-parented held-weapon socket is generated from right wrist559
// and local grip617. Captured pre-IK poses confirm 616 = 559 * 617, including
// native attacks. The grip varies with animation; never use adult sword offsets
// or freeze one idle sample. Capture before torso/idle/IK, apply after the hand.
struct Sample {
    struct HandShape {
        int count=0;
        int joint[48]{};
        int16_t parent[48]{}; // compact pose: wrist=0, descendant k=k+1
        fing::Aff relative[48]{};
    } handShape[2];
    avatar_rig::Owner owner{};
    const float *buffer=nullptr;
    uint32_t frame=0;
    fing::Aff local{};
    fing::Aff support{}; // native left wrist in the held item's frame
    bool supportPoseValid=false; // this sample's shown, finite, invertible wrist
    bool supportValid=false;
    bool valid=false;
    static bool finite(const fing::Aff &a) {
        for(float v:a.R)if(!std::isfinite(v))return false;
        for(float v:a.t)if(!std::isfinite(v))return false;
        return true;
    }
    bool capture(avatar_rig::Owner next,uint32_t tick,const int16_t *parents,
                 const float *pose,float nativeUnitsPerMeter,bool ownedDrawn=false) {
        *this={};
        if(!next.valid() || !pose || !avatar_rig::youngJin(parents,next.joints) || !fbik::parentsOk(parents,next.joints) ||
           parents[559]!=553 || parents[617]!=0 || !(nativeUnitsPerMeter>0) ||
           !std::isfinite(nativeUnitsPerMeter))return false;
        for(int j:{559,617})if(!fbik::shownJ(pose,j))return false;
        const auto hand=fing::fromPose(pose+559*16);
        const auto grip=fing::fromPose(pose+617*16);
        // A native stow can collapse OR park generated socket616 while the
        // authored hand-local617 remains valid. Only an exact-owner published
        // VR draw may disregard a shown parked616; ordinary/native cinematic
        // captures still require the original measured socket relationship.
        const bool drawn=fbik::shownJ(pose,616);
        fing::Aff inverse;
        if(ownedDrawn && (!finite(grip)||!fing::inv(grip,inverse)))return false;
        const auto item=drawn&&!ownedDrawn?fing::fromPose(pose+616*16):fing::mul(hand,grip);
        if(!finite(hand)||!finite(item)||!finite(grip)||!fing::inv(hand,inverse))return false;
        const auto relative=fing::mul(inverse,item);
        if(!finite(relative) || fing::len3f(relative.t)>.30f*nativeUnitsPerMeter)return false;
        for(int k=0;k<9;k++)if(fabsf(relative.R[k]-grip.R[k])>.002f)return false;
        for(int k=0;k<3;k++)if(fabsf(relative.t[k]-grip.t[k])>.0002f*nativeUnitsPerMeter)return false;
        owner=next;frame=tick;buffer=pose;local=grip;valid=true;
        bool leftValid=false;
        for(int side=0;side<2;side++) {
            const int wrist=side?559:523;fing::Aff inverse;
            const auto wristPose=fing::fromPose(pose+wrist*16);
            if(!fbik::shownJ(pose,wrist) || !finite(wristPose) || !fing::inv(wristPose,inverse)){
                // The left wrist supplies optional support, not ownership of
                // the right-hand sword. An unavailable support pose must not
                // discard this tick's valid owning hand and authored grip.
                if(side==0)continue;
                valid=false;return false;
            }
            if(side==0)leftValid=supportPoseValid=true;
            bool descendant[634]{};descendant[wrist]=true;
            for(int j=wrist+1;j<634;j++)if(parents[j]>=0 && descendant[parents[j]]) {
                descendant[j]=true;auto &shape=handShape[side];
                if(shape.count==48){valid=false;return false;}
                int parent=0;
                if(parents[j]!=wrist){
                    parent=-1;
                    for(int k=0;k<shape.count;k++)if(shape.joint[k]==parents[j]){parent=k+1;break;}
                    if(parent<0){valid=false;return false;}
                }
                const auto value=fing::mul(inverse,fing::fromPose(pose+j*16));
                if(!finite(value)){valid=false;return false;}
                shape.parent[shape.count]=int16_t(parent);shape.joint[shape.count]=j;shape.relative[shape.count++]=value;
            }
        }
        fing::Aff itemInverse;
        if(leftValid && fing::inv(item,itemInverse)) {
            support=fing::mul(itemInverse,fing::fromPose(pose+523*16));
            const float cm=nativeUnitsPerMeter*.01f;
            // Refuse a free/gesturing left hand; only a native hilt grip can
            // provide the support target. Measured idle is (4.9,-2.2,-14.4)cm.
            supportValid=finite(support) && support.t[2]<-5*cm && support.t[2]>-30*cm &&
                hypotf(support.t[0],support.t[1])<15*cm;
        }
        return true;
    }
    bool matches(avatar_rig::Owner now,uint32_t tick,const float *pose) const {
        return valid && owner.matches(now) && frame==tick && buffer==pose;
    }
    bool apply(avatar_rig::Owner now,uint32_t tick,float *pose,bool solved) const {
        if(!solved || !matches(now,tick,pose) || !fbik::shownJ(pose,559))return false;
        const auto hand=fing::fromPose(pose+559*16),item=fing::mul(hand,local);
        if(!finite(hand)||!finite(item))return false;
        fing::toPose(item,pose+616*16);return true;
    }
    bool applyFingers(avatar_rig::Owner now,uint32_t tick,float *pose,int side,float weight=1) const {
        if(side<0 || side>1 || !matches(now,tick,pose) || !handShape[side].count ||
           !std::isfinite(weight) || weight<0 || weight>1)return false;
        if(weight==0)return true;
        const auto wrist=fing::fromPose(pose+(side?559:523)*16);
        if(!finite(wrist))return false;
        const auto &shape=handShape[side];
        if(weight>=1){
            for(int k=0;k<shape.count;k++)fing::toPose(fing::mul(wrist,shape.relative[k]),pose+shape.joint[k]*16);
            return true;
        }
        // Support release shares the wrist's easing. Blend a compact parented
        // hand, not independent world positions (which shorten rotating fingers).
        float current[49*16],reference[49*16];int16_t parents[49];parents[0]=-1;
        fing::toPose(wrist,current);fing::toPose(wrist,reference);
        for(int k=0;k<shape.count;k++){
            if(shape.parent[k]<0||shape.parent[k]>k)return false;
            parents[k+1]=shape.parent[k];
            memcpy(current+(k+1)*16,pose+shape.joint[k]*16,64);
            fing::toPose(fing::mul(wrist,shape.relative[k]),reference+(k+1)*16);
        }
        pose_blend::Scratch<49> scratch;
        pose_blend::mixPose(current,reference,weight,parents,shape.count+1,nullptr,scratch);
        for(int k=0;k<shape.count;k++)memcpy(pose+shape.joint[k]*16,current+(k+1)*16,64);
        return true;
    }
};
}
