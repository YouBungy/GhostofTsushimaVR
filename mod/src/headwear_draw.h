#pragma once
#include <cstdint>
#include <cstring>
#include "headwear_ids.h"
// Read-only per-draw identity. A shared head joint or shared palette is NOT
// evidence that a draw is a hat. Unknown meshes retain the original binding.
namespace headwear_draw {
using Read=bool(*)(void*,uintptr_t,void*,size_t);
enum class Status { Headwear,Other,Unavailable,Changed,Invalid };
struct Binding {
    uintptr_t record=0,owner=0,object=0,binding=0,link=0,part=0,mesh=0;
    uintptr_t current=0,previous=0;uint64_t key=0;
};
template<class T>inline T field(const unsigned char *p,size_t offset){T value;std::memcpy(&value,p+offset,sizeof value);return value;}
inline bool pointer(uintptr_t p){return p>=0x10000 && p<0x0000800000000000ULL && !(p&7);}
inline Status snapshot(Read read,void *context,uintptr_t record,uintptr_t hero,Binding &out){
    out={};if(!read||!pointer(record)||!pointer(hero))return Status::Invalid;
    unsigned char r[0x20],b[0x70];Binding v;v.record=record;v.owner=hero;
    if(!read(context,record,r,sizeof r))return Status::Unavailable;
    v.object=field<uintptr_t>(r,8);v.binding=field<uintptr_t>(r,0x10);v.part=field<uintptr_t>(r,0x18);
    if(!pointer(v.binding)||!pointer(v.part))return Status::Other;
    if(!read(context,v.binding,b,sizeof b))return Status::Unavailable;
    v.link=field<uintptr_t>(b,0x20);
    if(field<uintptr_t>(b,0x68)!=hero || (v.link!=hero+0x500 && v.link!=hero+0x518))return Status::Other;
    v.current=field<uintptr_t>(b,8);v.previous=field<uintptr_t>(b,0x10);
    if(!read(context,v.part,&v.mesh,sizeof v.mesh))return Status::Unavailable;
    if(!pointer(v.mesh))return Status::Other;
    if(!read(context,v.mesh+0x50,&v.key,sizeof v.key))return Status::Unavailable;
    if(!headwear_ids::contains(v.key))return Status::Other;
    if(!pointer(v.current)||!pointer(v.previous))return Status::Unavailable;
    out=v;return Status::Headwear;
}
inline Status validate(Read read,void *context,const Binding &old){
    Binding current;const auto status=snapshot(read,context,old.record,old.owner,current);
    if(status!=Status::Headwear)return status==Status::Unavailable?status:Status::Changed;
    return current.object==old.object && current.binding==old.binding && current.link==old.link &&
        current.part==old.part && current.mesh==old.mesh && current.key==old.key &&
        current.current==old.current && current.previous==old.previous?Status::Headwear:Status::Changed;
}
// The renderer may use this local copy only after it has prepared BOTH palettes
// for the same pose/frame. Never patch the shared binding's pointers in place.
inline bool privateBinding(const Binding &identity,const void *source,size_t bytes,
                           uintptr_t current,uintptr_t previous,void *destination){
    if(!source||!destination||bytes<0x70||bytes>4096||!pointer(current)||!pointer(previous)||
       !headwear_ids::contains(identity.key)||!pointer(identity.record)||!pointer(identity.owner)||
       !pointer(identity.binding)||!pointer(identity.part)||!pointer(identity.mesh)||
       (identity.link!=identity.owner+0x500&&identity.link!=identity.owner+0x518))return false;
    const auto a=(uintptr_t)source,b=(uintptr_t)destination;
    if(a<=b?b-a<bytes:a-b<bytes)return false;
    const auto src=static_cast<const unsigned char*>(source);
    if(field<uintptr_t>(src,0x68)!=identity.owner||field<uintptr_t>(src,0x20)!=identity.link||
       field<uintptr_t>(src,8)!=identity.current||field<uintptr_t>(src,0x10)!=identity.previous)return false;
    std::memcpy(destination,source,bytes);
    auto dest=static_cast<unsigned char*>(destination);
    std::memcpy(dest+8,&current,sizeof current);std::memcpy(dest+0x10,&previous,sizeof previous);return true;
}
}
