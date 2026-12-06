#pragma once
#include "training_contact.h"

// Observation only: never grants a hit or changes the native plan. A physical
// contact and a later animated contact are separate stages, including misses.
namespace training_lifecycle {
using Context=training_thrust::Context;
struct Plan {uintptr_t interaction=0,result=0,target=0;int code=-1;bool valid=false;};
template<class Read> Plan readPlan(Context c,Read read) {
    Plan p{};uintptr_t combat=0,owner=0,token=0;int type=-1;
    if(!c.training||!c.hero||!c.epoch||!read(c.hero+0x9c8,&combat,sizeof combat)||!combat||
       !read(combat+0x28,&owner,sizeof owner)||owner!=c.hero||
       !read(combat+0x570,&p.interaction,sizeof p.interaction)||!p.interaction||
       // SetState owns combat+0x28; combat+0x570 is its weapon component,
       // whose +0x28 is a definition and +0x5A8 links back to combat. The
       // native pre-hit callback 0x870CE0 resolves combat+0x510 as target.
       !read(p.interaction+0x5a8,&owner,sizeof owner)||owner!=combat||
       !read(p.interaction+0x678,&p.result,sizeof p.result))return {};
    // The weapon can publish a result before acquiring a target. Retain that
    // input-time observation so an unchanged cached result is distinguishable.
    if(p.result&&(!read(p.result+0x28,&p.code,sizeof p.code)||p.code<0||p.code>11))return {};
    if(!p.result||!read(combat+0x510,&token,sizeof token)||!token||
       !read(token+0x30,&type,sizeof type)||(type!=0&&type!=1&&type!=7)||
       !read(token+0x38,&p.target,sizeof p.target)||!p.target||p.target==c.hero)return p;
    p.valid=true;return p;
}
enum End {Receiver=1,Expired,Replaced,Scene,ContextLost,InputChanged};
// Observation only. Counts pack game-thread/off-thread state4 calls into16-bit
// halves. Snapshot fields are the last observed before/after state; flow and
// failure fields accumulate conditions seen during this one owned input.
struct Delivery {
    uint32_t calls=0,before=0,after=0,flow=0,failures=0;
    uint64_t typedAt=0,markerAt=0,impactAt=0,activationAt=0;
};
struct Record {
    Context owner{};uint64_t inputAt=0,at=0,endAt=0,serial=0,stroke=0;
    uintptr_t target=0;int kind=-1,end=0,plan=-1;
    uint64_t firstActionAt=0,lastAction=0,launches=0,refusals=0;
    uint32_t reason=0,proof=0;
    Delivery delivery{};
};
struct Trace {
    Context inputOwner{};uint64_t inputAt=0,serial=0,firstActionAt=0,lastAction=0,launches=0;
    uint64_t typedAction=0,typedLaunch=0;bool ambiguousTyped=false;
    int kind=-1;Plan baseline{};Record pending{},queue[16]{};
    unsigned write=0,read=0;uint64_t dropped=0;
    Delivery delivery{};
    void timing(Context c,uint64_t seq,uint64_t now,uint64_t Delivery::*field){
        if(!training_contact::same(c,inputOwner)||!seq||seq!=serial||!now||delivery.*field)return;
        delivery.*field=now;
        if(pending.at&&pending.serial==seq&&training_contact::same(c,pending.owner))pending.delivery=delivery;
    }
    void observeDelivery(Context c,uint64_t seq,uint32_t flow,uint32_t failures,
                         uint32_t before=UINT32_MAX,uint32_t after=UINT32_MAX,int callback=0) {
        if(!training_contact::same(c,inputOwner)||!seq||seq!=serial)return;
        if(callback==1&&(delivery.calls&0xffffu)!=0xffffu)++delivery.calls;
        if(callback==2&&(delivery.calls>>16)!=0xffffu)delivery.calls+=0x10000u;
        if(before!=UINT32_MAX)delivery.before=before;if(after!=UINT32_MAX)delivery.after=after;
        delivery.flow|=flow;delivery.failures|=failures;
        if(pending.at&&pending.serial==seq&&training_contact::same(c,pending.owner))pending.delivery=delivery;
    }
    void finish(uint64_t now,End why) {
        if(!pending.at)return;
        pending.endAt=now;pending.end=why;
        if(write-read<16)queue[write++%16]=pending;else ++dropped;
        pending={};
    }
    void input(Context c,uint64_t now,uint64_t seq,int k,Plan before) {
        if(!c.training||!c.hero||!c.epoch||!seq)return;
        if(serial!=seq||!training_contact::same(c,inputOwner))finish(now,Replaced);
        inputOwner=c;inputAt=now;serial=seq;kind=k;baseline=before;
        firstActionAt=lastAction=launches=typedAction=typedLaunch=0;ambiguousTyped=false;
        delivery={};
    }
    void arm(const training_contact::Gate &g,uint64_t now) {
        if(!g.at||!training_contact::same(g.owner,inputOwner)||g.serial!=serial)return;
        if(pending.at&&pending.serial==g.serial&&pending.stroke==g.stroke&&pending.target==g.target)return;
        finish(now,Replaced);
        pending.owner=g.owner;pending.inputAt=inputAt;pending.at=g.at;pending.serial=g.serial;
        pending.stroke=g.stroke;pending.target=g.target;pending.kind=g.kind;
        pending.firstActionAt=firstActionAt;pending.lastAction=lastAction;pending.launches=launches;
        pending.delivery=delivery;
    }
    void noteTyped(uint64_t id){
        if(typedLaunch&&typedLaunch!=launches){ambiguousTyped=true;return;}
        typedAction=id;typedLaunch=launches;
    }
    void launch(Context c,uint64_t now,uint64_t seq,uint64_t id) {
        if(!id||!training_contact::same(c,inputOwner)||seq!=serial||now<inputAt||now-inputAt>1800)return;
        if(!firstActionAt)firstActionAt=now;lastAction=id;++launches;
        if(pending.at){pending.firstActionAt=firstActionAt;pending.lastAction=id;pending.launches=launches;}
    }
    void sample(Context c,uint64_t now,uint64_t seq,Plan current) {
        if(!pending.at)return;
        if(!training_contact::same(c,pending.owner)){finish(now,ContextLost);return;}
        if(seq!=pending.serial){finish(now,InputChanged);return;}
        if(now<pending.at||now-pending.at>1200){finish(now,Expired);return;}
        // Reused unchanged result objects are not evidence of this input's plan.
        // Likewise, a plan for a different enemy cannot explain this contact.
        if(launches&&baseline.valid&&current.valid&&current.target==pending.target&&
           (current.interaction!=baseline.interaction||
            current.result!=baseline.result||current.target!=baseline.target||current.code!=baseline.code))
            pending.plan=current.code;
    }
    void refusal(uint64_t seq,uint32_t reason,uint32_t proof) {
        if(pending.at&&pending.serial==seq){++pending.refusals;pending.reason=reason;pending.proof=proof;}
    }
    void receiver(uint64_t now,uint64_t seq,uintptr_t target) {
        if(pending.at&&pending.serial==seq&&pending.target==target)finish(now,Receiver);
    }
    void cancel(uint64_t now){finish(now,Scene);inputOwner={};serial=inputAt=firstActionAt=lastAction=launches=0;kind=-1;baseline={};}
    bool pop(Record &r){if(read==write)return false;r=queue[read++%16];return true;}
};
}
