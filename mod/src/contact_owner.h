#pragma once
#include "contact_shape_snapshot.h"
#include "contact_constraints.h"

// Callback-time native ownership resolution. Read values only: never call an
// engine virtual, retain an entity for later dereference, or cache a class by
// heap address. +38 is the attachment parent (native 849464 stores it; 849540
// walks it). The nearest character owns its attachments even while mounted.
namespace contact_owner {
using Read=contact_shape_snapshot::Read;
using Kind=contact_constraints::Kind;
enum class Status { Ok,Unavailable,Unsupported,Changed,Invalid };
struct Result { Kind kind=Kind::Other;uintptr_t actor=0;unsigned depth=0; };
struct Source {
    Read read=nullptr;void *context=nullptr;
    uintptr_t image=0;size_t imageBytes=0;
    uintptr_t player=0;
    uintptr_t carriedGadgetVtable=0;
    bool inImage(uintptr_t p,size_t size)const {
        return image&&imageBytes&&p>=image&&size<=imageBytes&&p-image<=imageBytes-size;
    }
    bool copy(uintptr_t p,void *out,size_t size)const {
        return read&&contact_shape_snapshot::pointer(p)&&read(context,p,out,size);
    }
};
struct Node {uintptr_t object=0,vtable=0,parent=0;uint32_t type=0;float health=0;bool hasHealth=false;};
inline bool same(const Node &a,const Node &b){
    return a.object==b.object&&a.vtable==b.vtable&&a.parent==b.parent&&a.type==b.type&&
        a.hasHealth==b.hasHealth&&(!a.hasHealth||a.health==b.health);
}
inline Status node(const Source &s,uintptr_t object,Node &n) {
    n={};n.object=object;
    if(!contact_shape_snapshot::pointer(object)||(object&7))return Status::Invalid;
    unsigned char header[0x40];
    if(!s.copy(object,header,sizeof header))return Status::Unavailable;
    n.vtable=contact_shape_snapshot::field<uintptr_t>(header,0);
    n.parent=contact_shape_snapshot::field<uintptr_t>(header,0x38);
    uintptr_t function=0;unsigned char code[6]{};
    if(!s.inImage(n.vtable,0x28))return Status::Unsupported;
    if(!s.copy(n.vtable+0x20,&function,sizeof function))return Status::Unavailable;
    if(!s.inImage(function,sizeof code))return Status::Unsupported;
    if(!s.copy(function,code,sizeof code))return Status::Unavailable;
    if(code[0]!=0xb8||code[5]!=0xc3)return Status::Unsupported; // mov eax,class;ret
    n.type=contact_shape_snapshot::field<uint32_t>(code,1);
    // Native reflection initializer gives entity11's subtree [11,146]. Reading
    // +38 from arbitrary unrelated game objects is not a valid parent walk.
    if(n.type<11||n.type>146)return Status::Unsupported;
    // Native character14's subclasses [14,17] share the health field used by
    // normal combat. 13/18 belong to its broader base: their liveness has NOT
    // been established and must not silently become World or Living.
    n.hasHealth=n.type>=14&&n.type<=17;
    if(n.hasHealth){
        if(!s.copy(object+0x1974,&n.health,sizeof n.health))return Status::Unavailable;
        if(!std::isfinite(n.health))return Status::Invalid;
    }
    return Status::Ok;
}
inline Status resolve(const Source &s,uintptr_t owner,Result &out) {
    out={};
    if(!s.read||!s.inImage(s.image,1)||!contact_shape_snapshot::pointer(s.player))return Status::Invalid;
    if(!owner){out.kind=Kind::World;return Status::Ok;}
    Node seen[16];unsigned count=0;Result found{};bool terminal=false;
    for(uintptr_t current=owner;current;) {
        if(count==16)return Status::Invalid;
        for(unsigned i=0;i<count;++i)if(seen[i].object==current)return Status::Invalid;
        auto &n=seen[count];const auto status=node(s,current,n);if(status!=Status::Ok)return status;++count;
        // Verified CAmmo/arrow/projectile classes can be parentless in flight.
        // Their missing character parent must not turn them into world geometry
        // for optional hand/weapon constraints or contact haptics. No inferred
        // contiguous type range: 30 and 31 have not been established here.
        // A carried sword or scabbard can keep its dedicated gadget owner
        // while the general entity parent is empty. Its measured visual
        // mesh is already produced by the hand/weapon adapter.
        const bool carriedGadget=n.type==24 && n.vtable==s.carriedGadgetVtable;
        if(carriedGadget||n.type==29||n.type==32||n.type==33){found.kind=Kind::ActorAttachment;terminal=true;break;}
        if(current==s.player){found.kind=Kind::Player;found.actor=current;terminal=true;break;}
        if(n.hasHealth){
            // Other actors' attached weapons are owned by the character, too.
            // Do not turn that ancestry into a solid hand/weapon obstruction.
            // Until an attachment has positive body-only evidence, omit it from
            // the new solver, including a weapon still parented to a corpse.
            found.kind=count>1?Kind::ActorAttachment:n.health>0?Kind::Living:Kind::Other;
            found.actor=current;terminal=true;break;
        }
        if(n.type==13||n.type==18)return Status::Unsupported;
        current=n.parent;
    }
    if(!terminal)found.kind=Kind::World;
    // Reparenting, deletion/reuse, death and type changes during the copy cannot
    // publish a collider under a classification from a different native sample.
    for(unsigned i=0;i<count;++i){Node check;const auto status=node(s,seen[i].object,check);
        if(status!=Status::Ok)return status;
        if(!same(seen[i],check))return Status::Changed;
    }
    found.depth=count;out=found;return Status::Ok;
}
inline bool classify(void *context,uintptr_t owner,Kind &kind){
    if(!context)return false;Result result;
    const auto &source=*static_cast<const Source*>(context);
    if(resolve(source,owner,result)!=Status::Ok)return false;
    // An engine can put both body and weapon shapes directly under its actor.
    // Ownership alone cannot distinguish them. This generic native-collider
    // adapter therefore excludes ALL actor-owned shapes until a separate
    // body-only producer proves their role. This includes Jin: his character
    // capsule/held gear must not stop the hands that drive it. His separately
    // constructed skeleton body volumes can still stop a weapon at his torso.
    // Never let a root-owned sword become a hand obstruction merely because its
    // owner is a living character.
    kind=result.actor?Kind::ActorAttachment:result.kind;
    return true;
}
}
