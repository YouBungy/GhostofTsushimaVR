#include "training_charge_move.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
using u8=uint8_t;using u64=uint64_t;
static unsigned thread=3;static std::atomic<unsigned> t_tick{3};
static unsigned GetCurrentThreadId(){return thread;}
static u64 now=2000;static u64 GetTickCount64(){return now;}
namespace vrin{static std::atomic<u64> nForced{7};}
namespace fp{static std::atomic<int> rigKind{634};}
static int lock=0;static void AcquireSRWLockShared(int*){}static void ReleaseSRWLockShared(int*){}
static void AcquireSRWLockExclusive(int*){}static void ReleaseSRWLockExclusive(int*){}
static training_thrust::Request request;static training_contact::Gate contactGate;
static training_thrust::Context live,inputOwner;static auto context(){return live;}
static u64 inputSerial=7;static int inputKind=2;
alignas(16) static u8 hero[0xa00],combat[0x580],component[0x620],asset[0x370],modes[4*0xe0],rows[4*0x58],defs[4][0x20],params[0x40];
alignas(16) static u8 pairs[3][0x58],ends[3][0x10],refs[3][0x10];
alignas(16) static u8 piercingClip[0x50];
static u8*g_base=nullptr;
static void check(bool v,const char*s){if(!v){std::fprintf(stderr,"FAIL %s\n",s);std::exit(1);}}
static bool gv_safe_copy(void*out,const void*src,size_t n){
    struct Region{const void*ptr;size_t size;};
    const Region allowed[]={{hero,sizeof hero},{combat,sizeof combat},{component,sizeof component},{asset,sizeof asset},
        {modes,sizeof modes},{rows,sizeof rows},{defs,sizeof defs},{params,sizeof params},
        {pairs,sizeof pairs},{ends,sizeof ends},{refs,sizeof refs},{piercingClip,sizeof piercingClip}};
    const auto address=(uintptr_t)src;
    for(auto r:allowed)if(address>=(uintptr_t)r.ptr&&n<=r.size&&address-(uintptr_t)r.ptr<=r.size-n){
        std::memcpy(out,src,n);return true;
    }
    return false;
}
template<class T>static void put(u8*p,size_t offset,T value){std::memcpy(p+offset,&value,sizeof value);}
#include "training_charge_move_game.inc"
static int calls=0;static u8*last=nullptr;static bool refusePrep=false,publishRow=false;
static uintptr_t native(u8*comp,u8*mode,u8*parameters){
    check(comp==component&&parameters==params,"native release keeps component and actual transition parameters");
    ++calls;last=mode;
    if(!(refusePrep&&mode==modes))put(component,0x5e8,(uintptr_t)mode);
    if(publishRow&&mode==modes)put(rows+2*0x58,0x40,1);
    return 0xa712;
}
static void reset(){
    now=2000;thread=t_tick=3;inputSerial=vrin::nForced=7;inputKind=2;fp::rigKind=634;
    std::memset(modes,0,sizeof modes);std::memset(rows,0,sizeof rows);std::memset(defs,0,sizeof defs);
    live={(uintptr_t)hero,5,true};inputOwner=live;
    put(hero,0x9c8,(uintptr_t)combat);put(combat,0x28,(uintptr_t)hero);put(component,0x5a8,(uintptr_t)combat);
    put(component,0x28,(uintptr_t)asset);put(component,0x5b0,(uintptr_t)rows);put(component,0x5e8,uintptr_t(0));
    put(asset,0x350,(uintptr_t)modes);put(asset,0x358,4);
    for(int i=0;i<4;++i){put(rows+i*0x58,0,(uintptr_t)defs[i]);put(rows+i*0x58,0x40,1);}
    put(defs[0],0x18,training_thrust::Tap::startAction);put(defs[1],0x18,0x9600081c23bec5caULL);
    put(defs[2],0x18,training_thrust::piercingAction);
    observedPreparation={};nativeThrustRoute={};contactGate={};
    request={};request.begin(live,now);request.inputSerial=7;request.stroke=987;paidStroke=issuedPaidStroke=987;
    put(combat,0x570,(uintptr_t)component);paidRefresh={};paidMove={};originalTrainingMove=native;calls=0;last=nullptr;refusePrep=publishRow=false;
}
static void pairedRow(int i,bool onGadget=false){
    auto*row=rows+i*0x58;
    put(row,0,uintptr_t(0));put(row,8,(uintptr_t)pairs[i]);
    put(pairs[i],0x50,(uintptr_t)ends[i]);put(ends[i],0,(uintptr_t)refs[i]);put(ends[i],8,(uintptr_t)(refs[i]+8));
    put(refs[i],0,(uintptr_t)defs[onGadget?3:i]);put(refs[i],8,(uintptr_t)defs[onGadget?i:3]);
}
static void nativeRouteCases(){
    for(int variant=0;variant<14;++variant){
        reset();request.prepared=true;
        put(defs[3],0x18,training_thrust::piercingAction);
        applyTrainingMove(component,modes,params,true);
        check(!paidRelease(live,now,7),"first ambiguous branch keeps the genuine game release");
        contactGate.arm(live,now,0x32000,987,7,2);
        put(piercingClip,0x38,(uintptr_t)hero);put(piercingClip,0x28,(uintptr_t)defs[3]);
        now+=406;applyTrainingMove(component,modes+3*0xe0,params,true);
        put(component,0x600,(uintptr_t)(rows+3*0x58));
        check(request.launch(live,now,training_thrust::piercingAction),"game selected its own natural Piercing action");
        if(variant==1)put(piercingClip,0x38,(uintptr_t)params);
        if(variant==2)put(component,0x600,(uintptr_t)(rows+2*0x58));
        if(variant==3)++contactGate.stroke;
        const auto learned=observeNativeThrust(live,7,987,piercingClip);
        check(learned==(variant>=1&&variant<=3?-1:3),"record only the actual paid original action and exact active row");
        if(variant==4){
            put(component,0x5e8,(uintptr_t)(modes+2*0xe0));put(component,0x600,(uintptr_t)(rows+2*0x58));
            observeNativeThrust(live,7,987,piercingClip);
        }
        if(variant==5)++live.epoch;
        inputOwner=live;now+=100;request={};request.begin(live,now);
        request.inputSerial=inputSerial=vrin::nForced=8;request.stroke=issuedPaidStroke=988;request.prepared=true;
        contactGate={};contactGate.arm(live,now,variant==6?0x32100:0x32000,988,8,2);
        if(variant==7)contactGate.kind=1;
        if(variant==8)fp::rigKind=655;
        if(variant==9||variant==13)contactGate={};
        if(variant==12)nativeThrustRoute.table.runtime=(uintptr_t)params; // buffer from the previous stroke
        applyTrainingMove(component,modes,params,true);
        if(variant==9){
            for(int i=0;i<15;++i){now+=14;refreshPaidMove();}
            check(!paidRelease(live,now,8)&&paidRefresh.attempts==1,"wait without scanning until this same thrust actually reaches the partner");
            contactGate.arm(live,now,0x32000,988,8,2);refreshPaidMove();
        }
            if(variant==13){
            // All scans ran before the weapon's contact callback armed the partner.
            paidRefresh.serial=8;paidRefresh.stroke=988;paidRefresh.component=(uintptr_t)component;
            paidRefresh.mode=(uintptr_t)modes;paidRefresh.finished=true;paidRefresh.attempts=5;
            contactGate.arm(live,now,0x32000,988,8,2);refreshPaidMove();
        }
        if(variant==10)contactGate.target=0x34000;
        if(variant==11)++contactGate.stroke;
        const bool eligible=variant==0||variant==9||variant==12||variant==13;
        check(paidRelease(live,now,8)==eligible,"only the exact observed row, partner and child rig can spend the physical charge");
        applyTrainingMove(component,modes+0xe0,params,true);
        check(last==modes+(eligible?3:1)*0xe0,"select the real game-chosen variant, never the first duplicate or an adult move");
    }
}
int main(){
    nativeRouteCases();
    reset();request.prepared=true;creditedSerial=0;
    const auto realClock=readChargeTime;
    readChargeTime=[](uint32_t& t){t=3000;return true;};
    put(component,0x5e8,(uintptr_t)modes);put(component,0x5f0,uint32_t(2989));
    put(defs[3],0x18,training_thrust::piercingAction);
    refreshPaidMove();
    uint32_t credited=0;std::memcpy(&credited,component+0x5f0,4);
    check(credited==2425&&creditedSerial==7&&!paidRelease(live,now,7),
          "ambiguous authored charge credits 400 ms once and lets the game choose its own branch");
    uint32_t temp=0;
    check(!training_charge_move::creditedStart(3000,2300,temp)&&
          !training_charge_move::creditedStart(3000,uint32_t(-14400),temp),
          "an old or invalid timestamp never receives another charge");
    readChargeTime=realClock;creditedSerial=0;
    for(int period:{8,11,14,33})for(int paired=0;paired<8;++paired){
        reset();for(int i=0;i<3;++i)if(paired&(1<<i))pairedRow(i);
        check(!paidRelease(live,now,7),"no release before actual preparation");
        check(applyTrainingMove(component,modes,params,true)==0xa712&&calls==1&&last==modes,"real heavy-start passes unmodified");
        now+=period;check(paidRelease(live,now,7),"first real native poll can use already-paid physical hold");
        applyTrainingMove(component,modes+0xe0,params,true);
        check(calls==2&&last==modes+2*0xe0&&paidMove.committed,"original short release selects authored Piercing");
        applyTrainingMove(component,modes+0xe0,params,true);
        check(last==modes+0xe0&&calls==3,"later ordinary attack cannot be replaced twice");
    }
    for(int test=0;test<6;++test){
        reset();pairedRow(2,test==0);
        switch(test){
        case 1:put(pairs[2],0x50,uintptr_t(0));break;
        case 2:put(ends[2],0,uintptr_t(0));break;
        case 3:put(ends[2],8,uintptr_t(0));break;
        case 4:put(refs[2],8,uintptr_t(0));break;
        case 5:put(rows+2*0x58,0,(uintptr_t)defs[3]);break;
        }
        applyTrainingMove(component,modes,params,true);
        check(!paidRelease(live,now,7),"gadget-only, unresolved pair, and native direct-slot precedence retain ordinary hold");
    }
    for(int test=0;test<4;++test){
        reset();inputSerial=6;inputKind=0;publishRow=true;put(rows+2*0x58,0x40,0);
        if(test==2)request.stroke++;
        applyTrainingMove(component,modes,params,true);
        check(!paidRelease(live,now,7),"unregistered input cannot release a button");
        inputSerial=7;inputKind=test==1?0:2;
        if(test==3)++live.epoch;
        const bool eligible=test==0;
        check(paidRelease(live,now,7)==eligible,"native down before noteInput retains only the exact subsequently registered request");
        applyTrainingMove(component,modes+0xe0,params,true);
        check(last==modes+(eligible?2:1)*0xe0,"finalized mode table and native down-edge receipt survive registration ordering");
    }
    // In the owner's 72 Hz run native heavy-start really launched, but
    // Piercing still followed 406/421 ms later. Reorder the actual weapon row
    // publication around the input handler instead of presuming it is ready.
    for(int test=0;test<9;++test){
        reset();
        put(rows+2*0x58,0x40,0);
        applyTrainingMove(component,modes,params,true);
        check(!paidRelease(live,now,7),"unready native assets cannot authorize early release");
        now+=14;request.prepared=test!=1;put(rows+2*0x58,0x40,1);
        if(test==2)issuedPaidStroke=0;
        if(test==3)vrin::nForced=8;
        if(test==4)put(component,0x5e8,(uintptr_t)(modes+0xe0));
        if(test==5)put(combat,0x570,uintptr_t(0));
        if(test==6)fp::rigKind=655;
        if(test==7)put(defs[3],0x18,training_thrust::piercingAction);
        if(test==8)++thread;
        refreshPaidMove();
        check(paidRelease(live,now,7)==(test==0),"only paid current child blade after genuine acknowledged down");
        if(test==0){
            applyTrainingMove(component,modes+0xe0,params,true);
            check(last==modes+2*0xe0&&paidMove.committed,"late-loaded genuine native rows use earliest following release");
            refreshPaidMove();check(paidRefresh.finished&&paidRefresh.attempts==1,"a resolved table is never rescanned");
        }
    }
    for(int publication:{2,3})for(int period:{8,11,14,33}){
        reset();put(rows+2*0x58,0x40,0);applyTrainingMove(component,modes,params,true);
        request.prepared=true;
        for(int step=1;step<=publication;++step){
            now+=period;if(step==publication)put(rows+2*0x58,0x40,1);
            refreshPaidMove();
            check(paidRelease(live,now,7)==(step==publication),"actual Piercing row may be published on second/third tick of the same native heavy start");
        }
        applyTrainingMove(component,modes+0xe0,params,true);
        check(paidMove.committed&&last==modes+2*0xe0,"later native row still converts one genuine short release to real Piercing");
    }
    reset();request.prepared=true;put(component,0x5e8,(uintptr_t)(modes+3*0xe0));
    now+=14;refreshPaidMove();check(!paidRelease(live,now,7),"previous unidentified mode cannot authorize");
    put(component,0x5e8,(uintptr_t)modes);now+=14;refreshPaidMove();
    check(paidRelease(live,now,7),"positively identified active preparation can arrive after an unidentified prior mode");
    for(int stop=0;stop<5;++stop){
        reset();put(rows+2*0x58,0x40,0);applyTrainingMove(component,modes,params,true);request.prepared=true;
        for(int i=0;i<40;++i){
            now+=8;refreshPaidMove();
            unsigned old=paidRefresh.attempts;refreshPaidMove();check(old==paidRefresh.attempts,"no second full scan in a single sample");
            if(i!=0)continue;
            if(stop==1)put(component,0x5e8,(uintptr_t)(modes+0xe0));
            if(stop==2){put(defs[3],0x18,training_thrust::piercingAction);put(rows+2*0x58,0x40,1);}
            if(stop==3){++vrin::nForced;put(rows+2*0x58,0x40,1);}
            if(stop==4){++live.epoch;put(rows+2*0x58,0x40,1);}
        }
        check(!paidRelease(live,now,7),"unknown, ambiguous, changed mode/serial or epoch cannot authorize early release");
        check(paidRefresh.attempts==(stop==0?5u:stop==2?2u:1u),"bounded scans and prompt retirement on true native changes");
    }
    for(int later=0;later<6;++later){
        reset();request.prepared=true;put(rows+2*0x58,0x40,0);
        applyTrainingMove(component,modes,params,true);
        // Same native Y is still outstanding. The owner's next physical light
        // was recognized while the original request was waiting for its mode.
        now+=14;refreshPaidMove();
        paidStroke=later==1?999:0;
        if(later==2)++vrin::nForced;
        if(later==3)++live.epoch;
        if(later==4)++request.stroke;
        if(later==5)inputKind=0;
        now+=14;put(rows+2*0x58,0x40,1);refreshPaidMove();
        const bool original=later==0||later==1;
        check(paidRelease(live,now,7)==original,"later unrelated physical swing preserves only the paid native input's own charge");
        applyTrainingMove(component,modes+0xe0,params,true);
        check(last==modes+(original?2:1)*0xe0,"genuine release after later light retains verified Piercing on the same actor/input only");
        if(original){applyTrainingMove(component,modes+0xe0,params,true);check(last==modes+0xe0,"one paid owner cannot grant a second Piercing");}
    }
    for(int test=0;test<13;++test){
        reset();
        switch(test){
        case 0:issuedPaidStroke=0;break;case 1:vrin::nForced++;break;case 2:live.epoch++;break;
        case 3:inputKind=1;break;case 4:fp::rigKind=655;break;case 5:thread++;break;
        case 6:put(defs[3],0x18,training_thrust::piercingAction);break;
        case 7:put(rows+2*0x58,0,uintptr_t(0));put(rows+2*0x58,8,(uintptr_t)defs[2]);break;
        case 8:put(component,0x5a8,(uintptr_t)asset);break;case 9:refusePrep=true;break;
        case 10:now+=training_thrust::lifeMs;break;case 11:put(rows+2*0x58,0x40,9);break;
        }
        applyTrainingMove(component,modes,params,test!=12);check(!paidRelease(live,now,vrin::nForced),"unproven input/table/actor keeps original long hold");
        applyTrainingMove(component,modes+2*0xe0,params,true);check(last==modes+2*0xe0&&calls==2,"natural long release fallback still selects native special");
    }
    for(int test=0;test<6;++test){
        reset();applyTrainingMove(component,modes,params,true);
        switch(test){
        case 0:put(component,0x5e8,(uintptr_t)(modes+3*0xe0));break;
        case 1:put(defs[2],0x18,0ULL);break;case 2:vrin::nForced++;break;
        case 3:++request.stroke;break;case 4:live.training=false;break;
        }
        applyTrainingMove(component,modes+0xe0,params,test!=5);
        check(last==modes+0xe0&&!paidMove.committed,"changed mode, asset, serial, stroke, scene or caller cannot redirect");
    }
    std::puts("PASS paid training charge via the current native weapon, prep and original Y release at 8/11/14/33ms; fallback and ownership controls");
}
