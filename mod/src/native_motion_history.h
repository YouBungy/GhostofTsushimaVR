#pragma once
#include <cstdint>
#include <cstring>
namespace native_motion_history {
// A successful native velocity producer, not merely permission to skip a pass.
// Resource, render, eye and reprojection must all match the consumer.
struct Stamp {
    uintptr_t resource=0;uint32_t frame=0;int eye=-1;
    unsigned char reprojection[192]{},previous[48]{};
    void clear(){resource=0;eye=-1;}
    void record(uintptr_t res,uint32_t tick,int e,const void *r,const void *p){
        resource=res;frame=tick;eye=e;std::memcpy(reprojection,r,192);std::memcpy(previous,p,48);
    }
    bool matches(uintptr_t res,uint32_t tick,int e,const void *r,const void *p)const{
        return resource&&resource==res&&frame==tick&&eye==e&&
            !std::memcmp(reprojection,r,192)&&!std::memcmp(previous,p,48);
    }
};
}
