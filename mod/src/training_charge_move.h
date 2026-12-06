#pragma once
#include "training_impact.h"

// Gadget_SetMode binds the requested 0xe0 entry to its own 0x58 runtime row.
// The native builder enumerates up to four 0x10 slots. A slot contains either
// a direct owner definition or a paired asset with separate owner/gadget
// definitions. Only an unambiguous, resident owner action can shorten a hold.
namespace training_charge_move {
using Context=training_thrust::Context;
struct Table {
    uintptr_t component=0, modes=0, runtime=0;
    int count=0;
    bool same(const Table&t)const{return component==t.component&&modes==t.modes&&runtime==t.runtime&&count==t.count;}
    int index(uintptr_t mode)const{
        if(!modes||mode<modes||(mode-modes)%0xe0)return -1;
        const auto k=(mode-modes)/0xe0;
        return k<(unsigned)count?static_cast<int>(k):-1;
    }
};
template<class Read> Table table(Context owner,uintptr_t comp,Read read){
    uintptr_t heroCombat=0,combat=0,actor=0,definition=0;
    Table t;t.component=comp;
    if(!owner.training||!owner.hero||!owner.epoch||!comp||
       !read(owner.hero+0x9c8,&heroCombat,8)||!heroCombat||
       !read(comp+0x5a8,&combat,8)||combat!=heroCombat||
       !read(combat+0x28,&actor,8)||actor!=owner.hero||
       !read(comp+0x28,&definition,8)||!definition||
       !read(definition+0x350,&t.modes,8)||!t.modes||
       !read(definition+0x358,&t.count,4)||t.count<=0||t.count>1024||
       !read(comp+0x5b0,&t.runtime,8)||!t.runtime)return {};
    return t;
}
enum Role { Unknown,Preparation,PlainHeavy,Piercing };
template<class Read> Role role(const Table&t,int index,Read read){
    if(index<0||index>=t.count)return Unknown;
    const auto row=t.runtime+0x58*index;int slots=0;
    if(!read(row+0x40,&slots,4)||slots<1||slots>4)return Unknown;
    Role result=Unknown;
    for(int k=0;k<slots;++k){
        uintptr_t def=0;uint64_t id=0;
        if(!read(row+0x10*k,&def,8))return Unknown;
        if(!def){
            uintptr_t pair=0,ends=0,ownerRef=0,gadgetRef=0,gadgetDef=0;
            if(!read(row+0x10*k+8,&pair,8))return Unknown;
            if(!pair)continue;
            // B0C8F3 constructs kind 2 from ends[0] and kind 3 from ends[1].
            // B0CF4F binds only kind 3 to the gadget; kind 2 uses combat.owner.
            if(!read(pair+0x50,&ends,8)||!ends||!read(ends,&ownerRef,8)||!ownerRef||
               !read(ownerRef,&def,8)||!def||!read(ends+8,&gadgetRef,8)||!gadgetRef||
               !read(gadgetRef,&gadgetDef,8)||!gadgetDef)return Unknown;
        }
        if(!read(def+0x18,&id,8))return Unknown;
        const Role next=(id==training_thrust::Tap::startAction||id==training_thrust::Tap::secondStartAction)?Preparation:
            id==training_thrust::piercingAction?Piercing:
            training_impact::kindOf(id)==1?PlainHeavy:Unknown;
        if(next==Unknown)continue;
        if(result!=Unknown&&result!=next)return Unknown;
        result=next;
    }
    return result;
}
template<class Read> uintptr_t uniquePiercing(const Table&t,Read read,bool*ambiguous=nullptr){
    if(ambiguous)*ambiguous=false;
    uintptr_t found=0;
    for(int i=0;i<t.count;++i)if(role(t,i,read)==Piercing){
        if(found){if(ambiguous)*ambiguous=true;return 0;}
        found=t.modes+0xe0*i;
    }
    return found;
}
struct Lease {
    Context owner{};Table table{};uintptr_t prep=0,charged=0;uint64_t serial=0,stroke=0;bool committed=false;uintptr_t learnedPartner=0;
    bool owns(Context c,uint64_t seq,uint64_t actualStroke)const{
        return seq&&seq==serial&&stroke&&stroke==actualStroke&&training_contact::same(c,owner);
    }
};
// Native mode timestamps use 1440 ticks per second, with bit zero carried
// through mode changes. Credit only the part of the hold not elapsed already.
inline bool creditedStart(uint32_t now,uint32_t start,uint32_t& next){
    constexpr unsigned ticks=training_thrust::holdMs*1440/1000;
    if(start==uint32_t(-14400))return false;
    const uint32_t age=(now&~1u)-(start&~1u);
    if(age>=ticks)return false;
    next=((now&~1u)-ticks)|(start&1u);
    return next!=uint32_t(-14400);
}
}
