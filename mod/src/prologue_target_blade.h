#pragma once
#include "game_layout.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "avatar_rig.h"

// Evidence of an existing native adult katana attachment, never permission to
// create/activate one. The caller must supply the exact live lesson generation
// and recheck current actor/generation before using the returned observation.
namespace prologue_target_blade {
const uintptr_t gadgetVtableRva=GV_RVA(0x11f6c90);
constexpr unsigned childLimit=64;
struct Context {
    uintptr_t hero=0;
    avatar_rig::Owner owner{};
    uint64_t generation=0;
    int rig=0;
    bool valid()const{return hero&&generation&&rig==655&&owner.valid()&&
        owner.model==hero&&owner.joints==655;}
};
struct Witness {
    uintptr_t component=0;
    Context context{};
    bool matches(const Context &c)const{return component&&c.valid()&&
        context.hero==c.hero&&context.generation==c.generation&&
        context.rig==c.rig&&context.owner.matches(c.owner);}
};
template<class T> static T field(const unsigned char *p,unsigned offset){
    T v{};std::memcpy(&v,p+offset,sizeof v);return v;
}
template<class Read> Witness attached(uintptr_t base,const Context &context,Read read){
    if(!base||!context.valid())return {};
    uintptr_t first=0;
    if(!read(context.hero+0x2c8,&first,sizeof first)||!first)return {};
    uintptr_t visited[childLimit]{},nexts[childLimit]{};unsigned used=0;
    uintptr_t found=0,foundTemplate=0;
    for(uintptr_t child=first;child;){
        if(used==childLimit||(child&7))return {};
        for(unsigned i=0;i<used;++i)if(visited[i]==child)return {}; // cycles
        unsigned char raw[0xf8]{};
        if(!read(child,raw,sizeof raw))return {};
        const uintptr_t next=field<uintptr_t>(raw,0x40);
        visited[used]=child;nexts[used++]=next;
        if(field<uintptr_t>(raw,0)==base+gadgetVtableRva){
            const uintptr_t definition=field<uintptr_t>(raw,0x28);int slot=-1;
            if(!definition||(definition&7)||!read(definition+0x330,&slot,sizeof slot))return {};
            if(slot==7){
                // A second slot7, including one no longer on the hand socket,
                // is ambiguous. The sheath's separate slot41 is never selected.
                if(found||field<uintptr_t>(raw,0x38)!=context.hero||
                   field<int>(raw,0xf0)!=637||!raw[0xf4])return {};
                found=child;foundTemplate=definition;
            }
        }
        child=next;
    }
    if(!found)return {};
    // A changed child chain or attachment during the bounded observation is
    // not a coherent witness. No retained component pointer grants authority.
    uintptr_t head=0;
    if(!read(context.hero+0x2c8,&head,sizeof head)||head!=first)return {};
    for(unsigned i=0;i<used;++i){uintptr_t next=0;
        if(!read(visited[i]+0x40,&next,sizeof next)||next!=nexts[i])return {};
    }
    unsigned char raw[0xf8]{};int slot=-1;
    if(!read(found,raw,sizeof raw)||field<uintptr_t>(raw,0)!=base+gadgetVtableRva||
       field<uintptr_t>(raw,0x28)!=foundTemplate||field<uintptr_t>(raw,0x38)!=context.hero||
       field<int>(raw,0xf0)!=637||!raw[0xf4]||
       !read(foundTemplate+0x330,&slot,sizeof slot)||slot!=7)return {};
    return {found,context};
}
}
