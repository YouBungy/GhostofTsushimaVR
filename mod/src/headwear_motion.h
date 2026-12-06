#pragma once
#include "game_layout.h"
#include <cstdint>
#include <cstring>
#include <cmath>

// AAD450's private constant block includes a previous-palette transform at
// +0x64. Native palettes need its animated entity-world correction. A hat's
// private previous palette already includes the final headset transform;
// it needs only rebasing from the previous gather origin to the current one.
// Observe the existing UploadAlloc hook; no extra allocation hook or global
// body transform write is required. Apply after AAD450 finishes its copy.
namespace headwear_motion {
struct Capture {
    bool armed=false,duplicate=false;void *block=nullptr;
    void observe(void *result,uint64_t bytes,bool allocator,uintptr_t caller){
        if(!armed||!result||bytes!=0x94||!allocator||caller!=GV_RVA(0xaad640))return;
        if(block){duplicate=true;return;}block=result;
    }
    bool finish(bool currentRead,unsigned previousRead,const float *previousOrigin,
                const float *currentOrigin,bool nativeIdentity)const {
        if(!armed||!block||duplicate||!currentRead||!previousRead||nativeIdentity||
           !previousOrigin||!currentOrigin)return false;
        float transform[12]{};transform[0]=transform[5]=transform[10]=1;
        for(unsigned i=0;i<3;++i){
            if(!std::isfinite(previousOrigin[i])||!std::isfinite(currentOrigin[i]))return false;
            // previousRead=1 is the native fallback to the CURRENT palette.
            transform[i*4+3]=previousRead==2?previousOrigin[i]-currentOrigin[i]:0.f;
            if(!std::isfinite(transform[i*4+3]))return false;
        }
        std::memcpy(static_cast<uint8_t*>(block)+0x64,transform,sizeof transform);
        return true;
    }
};
inline thread_local Capture capture;
struct Guard {
    Capture saved;
    Guard():saved(capture){capture={};}
    ~Guard(){capture=saved;}
};
}
