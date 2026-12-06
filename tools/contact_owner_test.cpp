#include "../mod/src/contact_owner.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace contact_owner;
struct Memory {
    static constexpr uintptr_t base=0x10000,image=0x50000,player=0x11000,enemy=0x14000,item=0x17000,root=0x1a000;
    std::vector<unsigned char> bytes=std::vector<unsigned char>(0x50000);
    unsigned headers=0;int mutation=0;
    template<class T>void put(uintptr_t p,T v){std::memcpy(bytes.data()+p-base,&v,sizeof v);}
    static bool read(void *c,uintptr_t p,void *out,size_t size){
        auto &m=*static_cast<Memory*>(c);
        if(p<base||size>m.bytes.size()||p-base>m.bytes.size()-size)return false;
        if(p==item&&size==0x40&&++m.headers==2){
            if(m.mutation==1)m.put(item+0x38,player);
            if(m.mutation==2)m.put(enemy+0x1974,0.f);
            if(m.mutation==3)m.put(enemy,uintptr_t(image+0x100+22*0x40));
        }
        std::memcpy(out,m.bytes.data()+p-base,size);return true;
    }
    void entity(uintptr_t p,unsigned type,uintptr_t parent=0,float health=100){
        const auto vt=image+0x100+type*0x40,fn=image+0x3000+type*8;
        put(p,vt);put(p+0x38,parent);put(p+0x1974,health);put(vt+0x20,fn);
        put(fn,uint8_t(0xb8));put(fn+1,uint32_t(type));put(fn+5,uint8_t(0xc3));
    }
    Source source(){return {read,this,image,0x10000,player};}
};
static void checkCarriedGadgetOwnership(){
    Memory m;auto src=m.source();constexpr uintptr_t gadget=Memory::image+0x100+24*0x40;
    src.carriedGadgetVtable=gadget;
    m.entity(Memory::enemy,14);m.entity(Memory::player,15);m.entity(Memory::root,11);
    unsigned filtered=0,ordinary=0,otherVtable=0;
    Kind kind;
    for(uintptr_t parent:{uintptr_t(0),Memory::root,Memory::enemy,Memory::player}){
        m.entity(Memory::item,24,parent);
        filtered+=classify(&src,Memory::item,kind)&&kind==Kind::ActorAttachment;
        m.entity(Memory::item,22,parent);
        ordinary+=classify(&src,Memory::item,kind)&&kind==(parent==Memory::player||parent==Memory::enemy?Kind::ActorAttachment:Kind::World);
    }
    m.entity(Memory::item,24);
    // Separate native vtables can share a numeric class; the added gate
    // recognizes only the carried-gadget table from the fingerprinted binary.
    constexpr uintptr_t second=gadget+0x2800;
    m.put(second+0x20,Memory::image+0x3000+24*8);m.put(Memory::item,second);
    otherVtable=classify(&src,Memory::item,kind)&&kind==Kind::World;
    std::printf("carried gear excluded %u/4; ordinary owners preserved %u/4; different vtable sharing class 24 preserved %u/1\n",filtered,ordinary,otherVtable);
    assert(filtered==4 && ordinary==4 && otherVtable);
}

int main(){
    checkCarriedGadgetOwnership();
    Memory m;Result r;auto s=m.source();
    m.entity(Memory::root,27);m.entity(Memory::player,15,Memory::root);
    m.entity(Memory::enemy,14);m.entity(Memory::item,22,Memory::enemy);
    assert(resolve(s,0,r)==Status::Ok&&r.kind==Kind::World);
    assert(resolve(s,Memory::item,r)==Status::Ok&&r.kind==Kind::ActorAttachment&&r.actor==Memory::enemy&&r.depth==2);
    assert(!contact_constraints::accepts(contact_constraints::Part::Hand,r.kind,true,true));
    assert(!contact_constraints::accepts(contact_constraints::Part::Weapon,r.kind,true,true));
    assert(resolve(s,Memory::enemy,r)==Status::Ok&&r.kind==Kind::Living); // actual body, not attached gear
    Kind generic;
    assert(classify(&s,Memory::enemy,generic)&&generic==Kind::ActorAttachment); // root-owned shape may still be a weapon
    assert(classify(&s,Memory::item,generic)&&generic==Kind::ActorAttachment);
    // Ownership includes attached meshes, not just collider == character.
    m.entity(Memory::item,22,Memory::player);
    assert(resolve(s,Memory::item,r)==Status::Ok&&r.kind==Kind::Player&&r.actor==Memory::player);
    assert(classify(&s,Memory::item,generic)&&generic==Kind::ActorAttachment);
    assert(classify(&s,Memory::player,generic)&&generic==Kind::ActorAttachment);
    // Riding another actor never classifies Jin as his mount or vice versa.
    m.entity(Memory::player,15,Memory::enemy);
    assert(resolve(s,Memory::item,r)==Status::Ok&&r.kind==Kind::Player);
    m.entity(Memory::item,22,Memory::enemy);m.entity(Memory::enemy,16,Memory::player);
    assert(resolve(s,Memory::item,r)==Status::Ok&&r.kind==Kind::ActorAttachment&&r.actor==Memory::enemy);
    m.entity(Memory::enemy,17,0,0);
    assert(resolve(s,Memory::item,r)==Status::Ok&&r.kind==Kind::ActorAttachment); // weapon still excluded after death
    assert(resolve(s,Memory::enemy,r)==Status::Ok&&r.kind==Kind::Other); // actual corpse is solid
    m.entity(Memory::item,22,Memory::root);
    assert(resolve(s,Memory::item,r)==Status::Ok&&r.kind==Kind::World);
    for(unsigned type:{29u,32u,33u})for(uintptr_t parent:{uintptr_t(0),Memory::root,Memory::enemy,Memory::player}){
        m.entity(Memory::item,type,parent);
        assert(resolve(s,Memory::item,r)==Status::Ok&&r.kind==Kind::ActorAttachment);
        assert(!contact_constraints::accepts(contact_constraints::Part::Weapon,r.kind,true,true));
        assert(!contact_constraints::accepts(contact_constraints::Part::Hand,r.kind,true,true));
    }
    for(int mutation:{1,2,3}){
        m.entity(Memory::item,22,Memory::enemy);m.entity(Memory::enemy,14);m.headers=0;m.mutation=mutation;
        assert(resolve(s,Memory::item,r)==Status::Changed&&r.actor==0);
    }
    m.mutation=0;m.entity(Memory::item,22,Memory::root);m.entity(Memory::root,11,Memory::item);
    assert(resolve(s,Memory::item,r)==Status::Invalid);
    for(unsigned type:{10,13,18,147}){m.entity(Memory::item,type);assert(resolve(s,Memory::item,r)==Status::Unsupported);}
    m.entity(Memory::item,22,0x90000);assert(resolve(s,Memory::item,r)==Status::Unavailable);
    m.entity(Memory::item,14,0,NAN);assert(resolve(s,Memory::item,r)==Status::Invalid);
    m.entity(Memory::item,22);m.put(Memory::item,uintptr_t(0x10000));assert(resolve(s,Memory::item,r)==Status::Unsupported);
    std::puts("contact owner: attachment ancestry, player precedence, living/dead characters, reparent/death/reuse, cycles and unsupported refusal PASS");
}
