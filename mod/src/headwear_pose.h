#pragma once
#include <cstdio>
#include <cstring>
#include <cstdint>
#include "fingers.h"
#include "skin_palette_math.h"

// A headwear-only palette. The CPU pose stays collapsed: its zero-scale head is
// a freshness marker used by the accepted body/IK code, not just a visibility flag.
// Some armor meshes share these bones. NEVER substitute this palette globally;
// select it only for verified owned headwear draws. Its up offset affects every
// joint in that private palette, keeping mixed head/neck weights rigid together.
namespace headwear_pose {
static constexpr unsigned capacity=1024;
// The head-hiding destination is an arbitrary collapse joint, sometimes in an
// arm. Hat reconstruction must follow an actual, unhidden head ancestor.
inline int anchor(const int16_t *parents,unsigned count,int head,const uint16_t *hidden,unsigned n){
    if(!parents||!hidden||!count||count>capacity||n>count||head<0||unsigned(head)>=count)return -1;
    bool selected[capacity]{};
    for(unsigned i=0;i<count;++i)if(parents[i]<-1||parents[i]>=int(i))return -1;
    for(unsigned i=0;i<n;++i){if(hidden[i]>=count)return -1;selected[hidden[i]]=true;}
    for(int j=parents[head];j>=0;j=parents[j])if(!selected[j])return j;
    return -1;
}
inline bool finitePose(const float *m){
    if(!m)return false;for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;return true;
}
struct Saved {
    uintptr_t owner=0;uint64_t epoch=0,selection=0;unsigned joints=0,neck=0,head=capacity;
    bool have=false,haveNativeNeck=false;uint8_t selected[capacity]{},nativeVisible[capacity]{};
    fing::Aff relative[capacity]{};
    void reset(){have=false;haveNativeNeck=false;owner=0;joints=0;std::memset(selected,0,sizeof selected);}
    bool capture(uintptr_t who,uint64_t generation,const float *pose,unsigned count,
                 unsigned neckIndex,const uint16_t *indices,unsigned n,bool copied,unsigned headIndex=capacity) {
        if(!who||!pose||!indices||!n||count>capacity||neckIndex>=count||n>count){reset();return false;}
        uint64_t signature=1469598103934665603ull;
        for(unsigned i=0;i<n;++i){signature^=indices[i];signature*=1099511628211ull;}
        const bool same=have&&owner==who&&epoch==generation&&joints==count&&neck==neckIndex&&selection==signature&&head==headIndex;
        if(copied){if(!same)reset();return same;}
        const bool hadVisibleNeck=same&&nativeVisible[neckIndex];
        reset();
        fing::Aff inverse;
        haveNativeNeck=finitePose(pose+neckIndex*16)&&fing::inv(fing::fromPose(pose+neckIndex*16),inverse);
        // Native shadow reconstruction needs a neck-relative pose. The worn
        // rigid hat only needs its authored head bind and visibility. A
        // transition can collapse the neck before the animation callback.
        if(!haveNativeNeck && headIndex>=count)return false;
        for(unsigned j=0;j<count;++j)
            nativeVisible[j]=finitePose(pose+j*16)&&fbik::len3f(pose+j*16)>=.01f;
        if(!haveNativeNeck&&hadVisibleNeck)nativeVisible[neckIndex]=1;
        for(unsigned i=0;i<n;++i){
            const unsigned j=indices[i];
            if(j>=count||j==neckIndex||selected[j]||!finitePose(pose+j*16)){reset();return false;}
            const auto joint=fing::fromPose(pose+j*16);
            // A hidden native gear joint is not a rest pose to resurrect.
            const float scale=fbik::len3f(pose+j*16);
            if(scale<.01f)continue;
            if(haveNativeNeck)relative[j]=fing::mul(inverse,joint);
            selected[j]=1;
        }
        bool any=false;for(unsigned j=0;j<count;++j)any|=selected[j]!=0;
        if(!any)return false;
        owner=who;epoch=generation;selection=signature;joints=count;neck=neckIndex;head=headIndex;have=true;return true;
    }
    bool build(uintptr_t who,uint64_t generation,const float *finalPose,unsigned count,
               const float *inverseBind,const float *renderWorld,const float *renderOrigin,
               float offsetMetres,float unitsPerMetre,float *privatePalette,
               const float *headset=nullptr,const float *eyeOffset=nullptr,bool shadowHead=false) const {
        if(!have||owner!=who||epoch!=generation||joints!=count||!finalPose||!inverseBind||
           !renderWorld||!renderOrigin||!privatePalette||!std::isfinite(offsetMetres)||
           std::fabs(offsetMetres)>.5f||!std::isfinite(unitsPerMetre)||unitsPerMetre<=0||
           ((!headset||shadowHead)&&(!haveNativeNeck||!finitePose(finalPose+neck*16))))return false;
        const uintptr_t dest=reinterpret_cast<uintptr_t>(privatePalette);
        const size_t bytes=count*12*sizeof(float);
        auto overlaps=[&](const float *p,size_t n){
            const auto src=reinterpret_cast<uintptr_t>(p);
            return dest<=src ? src-dest<bytes : dest-src<n;
        };
        if(overlaps(finalPose,count*16*sizeof(float))||overlaps(inverseBind,bytes)||
           overlaps(renderWorld,16*sizeof(float))||overlaps(renderOrigin,3*sizeof(float)))return false;
        fing::Aff parent{};
        if(!headset||shadowHead)parent=fing::fromPose(finalPose+neck*16);
        fing::Aff follow{},rigid{};
        if(headset){
            if(head>=count||!selected[head]||!finitePose(headset)||!eyeOffset)return false;
            // Bind axes define the authored head's orientation; animation must
            // not turn or squash a headset-attached hat. Use the entity/bind
            // scale for hats; shadow-only head restoration keeps its pose scale.
            fing::Aff rest;
            if(!fing::inv(fing::fromRows34(inverseBind+head*12),rest))return false;
            fing::Aff current{};
            if(shadowHead)current=fing::mul(fing::fromPose(renderWorld),fing::mul(parent,relative[head]));
            const auto scaleSource=shadowHead?current:fing::mul(fing::fromPose(renderWorld),rest);
            for(unsigned axis=0;axis<3;++axis){
                float a=0,b=0;
                for(unsigned r=0;r<3;++r){a+=rest.R[r*3+axis]*rest.R[r*3+axis];b+=scaleSource.R[r*3+axis]*scaleSource.R[r*3+axis];}
                if(!(a>1e-8f&&b>1e-8f)||!std::isfinite(a+b))return false;
                const float scale=std::sqrt(b/a);
                for(unsigned r=0;r<3;++r)rest.R[r*3+axis]*=scale;
            }
            rest.t[0]=rest.t[1]=rest.t[2]=0;
            auto target=fing::mul(fing::fromPose(headset),rest);
            for(unsigned r=0;r<3;++r){
                if(!std::isfinite(eyeOffset[r]))return false;
                for(unsigned a=0;a<3;++a)target.t[r]-=headset[a*4+r]*eyeOffset[a];
                target.t[r]+=headset[8+r]*offsetMetres*unitsPerMetre;
                // build() below subtracts this origin, so express the target
                // in that same palette coordinate space before taking delta.
                target.t[r]-=renderOrigin[r];
            }
            // Only restored head shadows follow the animated neck. Rigid hat
            // rows do not use this transform: a transient collapsed neck must
            // not make a valid headset attachment disappear for one draw.
            if(shadowHead){
                auto relativeCurrent=current;
                for(unsigned r=0;r<3;++r)relativeCurrent.t[r]-=renderOrigin[r];
                fing::Aff inverse;
                if(!fing::inv(relativeCurrent,inverse))return false;
                follow=fing::mul(target,inverse);
            }
            // A worn hat is one rigid attachment, not the animated neck plus
            // independently animated/cloth-weighted pieces. Mapping every
            // visible influence through the authored head bind gives the same
            // model-to-headset transform, irrespective of the running pose.
            rigid=fing::mul(target,fing::fromRows34(inverseBind+head*12));
        }
        // Caller-owned private destination; caller must publish it only on success.
        // No original pose, inverse bind, world array or shared palette is written.
        for(unsigned j=0;j<count;++j){
            if(headset&&!shadowHead){
                for(unsigned r=0;r<3;++r){
                    for(unsigned c=0;c<3;++c)privatePalette[j*12+r*4+c]=nativeVisible[j]?rigid.R[r*3+c]:0.f;
                    privatePalette[j*12+r*4+3]=rigid.t[r];
                }
                for(unsigned k=0;k<12;++k)if(!std::isfinite(privatePalette[j*12+k]))return false;
                continue;
            }
            const float *p=finalPose+j*16;float recovered[16];
            if(selected[j]){fing::toPose(fing::mul(parent,relative[j]),recovered);p=recovered;}
            if(!skin_palette_math::build(p,inverseBind+j*12,renderWorld,renderOrigin,privatePalette+j*12))return false;
            if(headset&&(!shadowHead||selected[j])){
                const auto aligned=fing::mul(follow,fing::fromRows34(privatePalette+j*12));
                for(unsigned r=0;r<3;++r){
                    for(unsigned c=0;c<3;++c)privatePalette[j*12+r*4+c]=aligned.R[r*3+c];
                    privatePalette[j*12+r*4+3]=aligned.t[r];
                }
            }else if(!headset)privatePalette[j*12+11]+=offsetMetres*unitsPerMetre; // legacy native placement
            for(unsigned k=0;k<12;++k)if(!std::isfinite(privatePalette[j*12+k]))return false;
        }
        return true;
    }
};
}
