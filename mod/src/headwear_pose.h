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
    uintptr_t owner=0;uint64_t epoch=0,selection=0;unsigned joints=0,neck=0;
    bool have=false;uint8_t selected[capacity]{};
    fing::Aff relative[capacity]{};
    void reset(){have=false;owner=0;joints=0;std::memset(selected,0,sizeof selected);}
    bool capture(uintptr_t who,uint64_t generation,const float *pose,unsigned count,
                 unsigned neckIndex,const uint16_t *indices,unsigned n,bool copied) {
        if(!who||!pose||!indices||!n||count>capacity||neckIndex>=count||n>count){reset();return false;}
        uint64_t signature=1469598103934665603ull;
        for(unsigned i=0;i<n;++i){signature^=indices[i];signature*=1099511628211ull;}
        const bool same=have&&owner==who&&epoch==generation&&joints==count&&neck==neckIndex&&selection==signature;
        if(copied){if(!same)reset();return same;}
        reset();
        if(!finitePose(pose+neckIndex*16))return false;
        const auto parent=fing::fromPose(pose+neckIndex*16);fing::Aff inverse;
        if(!fing::inv(parent,inverse))return false;
        for(unsigned i=0;i<n;++i){
            const unsigned j=indices[i];
            if(j>=count||j==neckIndex||selected[j]||!finitePose(pose+j*16)){reset();return false;}
            const auto joint=fing::fromPose(pose+j*16);
            // A hidden native gear joint is not a rest pose to resurrect.
            const float scale=fbik::len3f(pose+j*16);
            if(scale<.01f)continue;
            relative[j]=fing::mul(inverse,joint);selected[j]=1;
        }
        bool any=false;for(unsigned j=0;j<count;++j)any|=selected[j]!=0;
        if(!any)return false;
        owner=who;epoch=generation;selection=signature;joints=count;neck=neckIndex;have=true;return true;
    }
    bool build(uintptr_t who,uint64_t generation,const float *finalPose,unsigned count,
               const float *inverseBind,const float *renderWorld,const float *renderOrigin,
               float offsetMetres,float unitsPerMetre,float *privatePalette) const {
        if(!have||owner!=who||epoch!=generation||joints!=count||!finalPose||!inverseBind||
           !renderWorld||!renderOrigin||!privatePalette||!std::isfinite(offsetMetres)||
           std::fabs(offsetMetres)>.5f||!std::isfinite(unitsPerMetre)||unitsPerMetre<=0||
           !finitePose(finalPose+neck*16))return false;
        const uintptr_t dest=reinterpret_cast<uintptr_t>(privatePalette);
        const size_t bytes=count*12*sizeof(float);
        auto overlaps=[&](const float *p,size_t n){
            const auto src=reinterpret_cast<uintptr_t>(p);
            return dest<=src ? src-dest<bytes : dest-src<n;
        };
        if(overlaps(finalPose,count*16*sizeof(float))||overlaps(inverseBind,bytes)||
           overlaps(renderWorld,16*sizeof(float))||overlaps(renderOrigin,3*sizeof(float)))return false;
        const auto parent=fing::fromPose(finalPose+neck*16);
        // Caller-owned private destination; caller must publish it only on success.
        // No original pose, inverse bind, world array or shared palette is written.
        for(unsigned j=0;j<count;++j){
            const float *p=finalPose+j*16;float recovered[16];
            if(selected[j]){fing::toPose(fing::mul(parent,relative[j]),recovered);p=recovered;}
            if(!skin_palette_math::build(p,inverseBind+j*12,renderWorld,renderOrigin,privatePalette+j*12))return false;
            privatePalette[j*12+11]+=offsetMetres*unitsPerMetre; // game world Z is vertical
            if(!std::isfinite(privatePalette[j*12+11]))return false;
        }
        return true;
    }
};
}
