#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include "prologue_target_blade.h"
namespace {
constexpr uintptr_t base=0x140000000,hero=0x10000,children=0x20000,templates=0x40000;
static unsigned char actor[0x400],child[65][0x100],definition[65][0x400];
static unsigned reads=0;static int mutate=0;
template<class T> void put(unsigned char*p,unsigned at,T value){std::memcpy(p+at,&value,sizeof value);}
static bool read(uintptr_t address,void*out,size_t size){
    ++reads;
    if(address>=hero&&address+size<=hero+sizeof actor){
        if(mutate==1&&reads>4&&address==hero+0x2c8)return false;
        std::memcpy(out,actor+(address-hero),size);return true;
    }
    if(address>=children&&address+size<=children+sizeof child){
        if(mutate==2&&reads>4&&address==children+0x40)return false;
        std::memcpy(out,(unsigned char*)child+(address-children),size);
        if(mutate==3&&address==children&&reads>4&&size==0xf8)put((unsigned char*)out,0xf0,592);
        return true;
    }
    if(address>=templates&&address+size<=templates+sizeof definition){std::memcpy(out,(unsigned char*)definition+(address-templates),size);return true;}
    return false;
}
static prologue_target_blade::Context context(){return{hero,{hero,3,655},7,655};}
static void reset(unsigned count=2){
    std::memset(actor,0,sizeof actor);std::memset(child,0,sizeof child);std::memset(definition,0,sizeof definition);reads=0;mutate=0;
    put(actor,0x2c8,children);
    for(unsigned i=0;i<count;++i){
        put(child[i],0,base+prologue_target_blade::gadgetVtableRva);
        put(child[i],0x28,templates+i*0x400);put(child[i],0x38,hero);
        put(child[i],0x40,i+1<count?children+(i+1)*0x100:uintptr_t(0));
        put(child[i],0xf0,i?592:637);child[i][0xf4]=1;
        put(definition[i],0x330,i?41:7);
    }
}
}
int main(){
    using namespace prologue_target_blade;
    reset();auto c=context();auto witness=attached(base,c,read);
    assert(witness.component==children&&witness.matches(c));
    auto changed=c;changed.generation++;assert(!witness.matches(changed));
    changed=c;changed.owner.epoch++;assert(!witness.matches(changed));
    changed=c;changed.hero++;assert(!witness.matches(changed));
    for(int negative=0;negative<14;++negative){reset();c=context();
        switch(negative){
        case 0:c.generation=0;break;
        case 1:c.rig=634;break;
        case 2:c.owner.joints=634;break;
        case 3:c.owner.epoch=0;break;
        case 4:c.owner.model++;break;
        case 5:put(child[0],0xf0,592);break;
        case 6:put(child[0],0x38,hero+8);break;
        case 7:child[0][0xf4]=0;break;
        case 8:put(definition[0],0x330,41);break;
        case 9:put(child[0],0,base+gadgetVtableRva+8);break;
        case 10:put(child[1],0x40,children);break;
        case 11:put(definition[1],0x330,7);put(child[1],0xf0,637);break;
        case 12:put(child[0],0x28,uintptr_t(0x999000));break;
        case 13:put(child[1],0x40,uintptr_t(0x999000));break;
        }
        assert(!attached(base,c,read).component);
    }
    reset(64);assert(attached(base,context(),read).component==children);assert(reads<200);
    reset(65);assert(!attached(base,context(),read).component);assert(reads<200);
    for(int m=1;m<=3;++m){reset();mutate=m;assert(!attached(base,context(),read).component);}
    // The witness is observational: every byte remains unchanged.
    reset();unsigned char a0[sizeof actor],c0[sizeof child],d0[sizeof definition];
    std::memcpy(a0,actor,sizeof actor);std::memcpy(c0,child,sizeof child);std::memcpy(d0,definition,sizeof definition);
    assert(attached(base,context(),read).component);
    assert(!std::memcmp(a0,actor,sizeof actor)&&!std::memcmp(c0,child,sizeof child)&&!std::memcmp(d0,definition,sizeof definition));
    std::puts("prologue native blade attachment witness PASS");
}
