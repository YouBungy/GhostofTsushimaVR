#include "../mod/src/native_glyph_probe.h"
#include <cassert>
#include <cstdio>
#include <array>
int main(){
    std::array<uint8_t,4096> memory{};
    auto put=[&](size_t a,auto value){memcpy(memory.data()+a,&value,sizeof value);};
    put(0x110,uintptr_t(0x400));put(0x128,uintptr_t(0x300));put(0x130,int32_t(1));
    put(0x30c,int32_t(0));put(0x310,int32_t(3));
    put(0x400,uint16_t('A'));put(0x410,uint16_t(0xf236));put(0x412,uint16_t(42));
    put(0x420,uint16_t(0xf083));put(0x422,uint16_t(0x8007));
    auto read=[&](uintptr_t a,void *out,size_t n){if(a>memory.size()||n>memory.size()-a)return false;memcpy(out,memory.data()+a,n);return true;};
    native_glyph_probe::Snapshot s;
    assert(native_glyph_probe::capture(0x100,read,s)&&s.count==2);
    assert(s.glyphs[0].code==0xf236&&s.glyphs[0].index==42&&s.glyphs[0].position==1);
    assert(s.glyphs[1].code==0xf083&&s.glyphs[1].index==0x8007);
    const auto before=memory;assert(native_glyph_probe::capture(0x100,read,s)&&memory==before);
    for(int bad:{-1,9,INT32_MAX}){put(0x130,int32_t(bad));assert(!native_glyph_probe::capture(0x100,read,s)&&!s.count);}
    put(0x130,int32_t(1));put(0x30c,int32_t(-1));assert(!native_glyph_probe::capture(0x100,read,s));
    put(0x30c,int32_t(4));assert(!native_glyph_probe::capture(0x100,read,s));
    put(0x30c,int32_t(0));put(0x310,int32_t(513));assert(!native_glyph_probe::capture(0x100,read,s));
    put(0x310,int32_t(3));put(0x110,UINTPTR_MAX-8);assert(!native_glyph_probe::capture(0x100,read,s));
    assert(!native_glyph_probe::capture(UINTPTR_MAX-8,read,s));
    puts("PASS native glyph observation: private-use sequence, index flags, no writes, invalid ranges/pointers rejected");
}
