#pragma once
#include "training_contact.h"

// Candidate only. A native SetState(4) may defer its already-approved contact
// until the weapon's native activation catches up. Never create that target or
// repeat the script event that approved it.
namespace training_native_pending {
using Context=training_thrust::Context;
enum Flow:uint32_t {InputEligible=1,AfterEligible=2,WitnessAccepted=4,ReleaseSeen=8,Ready=16,Claimed=32,MaskPublished=64,ActivationCalled=128};
enum Failure:uint32_t {OffThread=1,Signature=2,InputOwner=4,InputSerial=8,InputKind=16,InputDenied=32,Action=64,
    NoWitness=128,Used=256,WitnessAge=512,Owner=1024,GateOwner=2048,Consumed=4096,GateSerial=8192,GateAge=16384,
    Target=32768,Snapshot=65536,Identity=131072,State=262144,Stamp=524288,Pending=1048576,Active=2097152,
    Claim=4194304,Mask=8388608,WitnessDeclined=16777216,InputAge=33554432};
struct Native {
    uintptr_t combat=0,weapon=0,target=0,pending=0,definition=0,params=0;
    uint32_t stamp=0,mask=0,bit=0;int state=-1;uint8_t active=0;
    bool valid=false;
};
template<class Read> Native observe(Context c,Read read) {
    Native n;uintptr_t owner=0,back=0,token=0,list=0;int type=-1,count=0;
    if(!c.training||!c.hero||!c.epoch||
       !read(c.hero+0x9c8,&n.combat,sizeof n.combat)||!n.combat||
       !read(n.combat+0x28,&owner,sizeof owner)||owner!=c.hero||
       !read(n.combat+0x570,&n.weapon,sizeof n.weapon)||!n.weapon||
       !read(n.weapon+0x5a8,&back,sizeof back)||back!=n.combat||
       !read(n.combat+0x500,&n.state,sizeof n.state)||
       !read(n.combat+0x504,&n.stamp,sizeof n.stamp)||
       !read(n.combat+0x580,&n.definition,sizeof n.definition)||!n.definition||
       !read(n.combat+0x578,&n.params,sizeof n.params)||!n.params||
       !read(n.combat+0x510,&token,sizeof token)||!token||
       !read(token+0x30,&type,sizeof type)||(type!=0&&type!=1&&type!=7)||
       !read(token+0x38,&n.target,sizeof n.target)||!n.target||
       !read(n.weapon+0x780,&n.pending,sizeof n.pending)||
       !read(n.weapon+0x778,&n.active,sizeof n.active)||n.active>1||
       !read(n.combat+0x1f38,&n.mask,sizeof n.mask)||
       !read(n.combat+0x40,&list,sizeof list)||!list||
       !read(n.combat+0x48,&count,sizeof count)||count<1||count>32)return {};
    for(int i=0;i<count;++i){uintptr_t item=0;if(!read(list+sizeof(uintptr_t)*i,&item,sizeof item))return {};
        if(item==n.weapon){if(n.bit)return {};n.bit=uint32_t(1)<<i;}}
    if(!n.bit||((n.mask&n.bit)!=0)!=(n.active!=0))return {};
    n.valid=true;return n;
}
inline bool sameNative(const Native&a,const Native&b){
    return a.valid&&b.valid&&a.combat==b.combat&&a.weapon==b.weapon&&
        a.target==b.target&&a.definition==b.definition&&a.params==b.params&&a.bit==b.bit;
}
struct Witness {
    Context owner{};Native native{};uint64_t serial=0,at=0;bool used=false;
    bool note(Context beforeOwner,Context afterOwner,uint64_t inputBefore,uint64_t inputAfter,
              uint64_t now,int requested,const Native&before,const Native&after){
        // An old same-target pending pointer is not permission for a new input.
        // Only this real transition created it; a declined event stays empty.
        if(requested!=4||!training_contact::same(beforeOwner,afterOwner)||!inputBefore||
           inputBefore!=inputAfter||!sameNative(before,after)||before.state==4||after.state!=4||
           before.pending||after.pending!=after.target||after.active)return false;
        owner=afterOwner;native=after;serial=inputAfter;at=now;used=false;return true;
    }
    bool ready(Context c,uint64_t now,uint64_t input,const training_contact::Gate&gate,const Native&live)const{
        return !used&&at&&now>=at&&now-at<=1200&&training_contact::same(c,owner)&&
            training_contact::same(c,gate.owner)&&!gate.consumed&&gate.serial==serial&&input==serial&&
            gate.at&&now>=gate.at&&now-gate.at<=1200&&gate.target==native.target&&
            sameNative(native,live)&&live.state==4&&live.stamp==native.stamp&&
            live.pending==native.target&&!live.active;
    }
    // Diagnostic mirror only: ready() above remains the gameplay authority.
    uint32_t failures(Context c,uint64_t now,uint64_t input,const training_contact::Gate&gate,const Native&live)const{
        return (!at?NoWitness:0u)|(used?Used:0u)|(!at||now<at||now-at>1200?WitnessAge:0u)|
            (!training_contact::same(c,owner)?Owner:0u)|(!training_contact::same(c,gate.owner)?GateOwner:0u)|
            (gate.consumed?Consumed:0u)|(gate.serial!=serial||input!=serial?GateSerial:0u)|
            (!gate.at||now<gate.at||now-gate.at>1200?GateAge:0u)|(gate.target!=native.target?Target:0u)|
            (!live.valid?Snapshot:0u)|(!sameNative(native,live)?Identity:0u)|(live.state!=4?State:0u)|
            (live.stamp!=native.stamp?Stamp:0u)|(live.pending!=native.target?Pending:0u)|(live.active?Active:0u);
    }
    template<class Store,class Open>
    bool deliver(Context c,uint64_t now,uint64_t input,const training_contact::Gate&gate,
                 const Native&live,Store storeMask,Open open){
        if(!ready(c,now,input,gate,live))return false;
        // Keep B23840's native mask consistent with 87C000; otherwise its next
        // unchanged desired-zero pass cannot close the activation we introduced.
        // No other weapon bit is changed. Publish before the reentrant native call.
        if(!storeMask(live.combat+0x1f38,live.mask,live.mask|live.bit))return false;
        used=true;open(live.weapon);return true;
    }
};
}
