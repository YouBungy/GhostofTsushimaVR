#pragma once
#include <cstdint>
#include <cstring>

// Read-only observation of the verified native text layout. No font mutation.
namespace native_glyph_probe {
struct Glyph { uint16_t code, index; uint32_t position; };
struct Snapshot { Glyph glyphs[64]{}; unsigned count=0; };
template<class Read> bool capture(uintptr_t layout, Read read, Snapshot &out) {
    out={};
    uintptr_t chars=0,lines=0; int32_t count=0;
    auto field=[&](uintptr_t base,uintptr_t offset,void *dst,size_t n){
        return base && offset<=UINTPTR_MAX-base && read(base+offset,dst,n);
    };
    if(!field(layout,0x10,&chars,8)||!field(layout,0x28,&lines,8)||
       !field(layout,0x30,&count,4)||count<0||count>8)return false;
    Snapshot result; unsigned scanned=0;
    for(int i=0;i<count;i++) {
        int32_t range[2];
        if(!field(lines,uintptr_t(i)*28+12,range,sizeof range)||range[0]<0||
           range[1]<range[0]||range[1]>512)return false;
        for(int j=range[0];j<range[1];j++) {
            if(++scanned>256)return false;
            uint16_t entry[2];
            if(!field(chars,uintptr_t(j)*16,entry,sizeof entry))return false;
            if(entry[0]>=0xe000&&entry[0]<=0xf8ff) {
                if(result.count==64)return false;
                result.glyphs[result.count++]={entry[0],entry[1],(uint32_t)j};
            }
        }
    }
    out=result;return true;
}
}
