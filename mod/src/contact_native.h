#pragma once
#include "contact_control.h"
#include "contact_owner.h"

// This is the sole owner of the native segment-query hook. The diagnostic
// observer shares it instead of trying to detour the same function twice.
// Feature requests come from the body adapter; no request means no acquisition.
namespace contact_native {
using Fn=int (*)(u8 *,unsigned,unsigned,const float *,const void *,u8 **,unsigned,u8 *);
static Fn original=nullptr,observer=nullptr;
static auto &service=contact_control::service;
static auto &enabled=contact_control::enabled;
static thread_local uintptr_t callerAddress=0;
static thread_local bool acquiring=false;
static std::atomic<u64> captures{0},failed{0},wrongPhase{0};
static uint64_t nowNs(){return contact_control::nowNs();}
static uintptr_t caller(){return callerAddress;}
static bool copy(void *,uintptr_t p,void *out,size_t bytes){
    if(!p||!out||!bytes||!readable((const void*)p,bytes))return false;
    memcpy(out,(const void*)p,bytes);return true;
}
static void acquire(u8 *manager,unsigned flags,unsigned count,const void *filter,unsigned capacity,int result){
    if(!enabled.load(std::memory_order_relaxed)||acquiring||!original)return;
    // This is the synchronous, main-thread seam already measured by the native
    // repeat/reject/owned-copy controls. Other native worker queries are NOT an
    // authorization to call into the physics engine from an animation thread.
    if(callerAddress-(uintptr_t)g_base!=0x66b0ae||flags!=0||count!=4||capacity!=256||
       result<0||result>256||!filter||!readable(filter,16)||
       *(const uintptr_t*)filter!=(uintptr_t)g_base+0x66e430){++wrongPhase;return;}
    contact_service::Request request;if(!service.begin(nowNs(),request))return;
    auto batch=std::make_shared<contact_capture::Batch>();
    batch->units=request.units;batch->originNative=request.origin;
    batch->minimumNative=request.minimum;batch->maximumNative=request.maximum;
    const auto hero=fp::heroPtr();
    if(!hero||request.player!=(uintptr_t)hero||!readable(hero,0x40)||g_playFlat){
        batch->status=contact_capture::Status::Changed;
        service.finish(request,nowNs(),std::move(batch));++failed;return;
    }
    uintptr_t terrain=0;copy(nullptr,(uintptr_t)g_base+0x339bcc0,&terrain,sizeof terrain);
    const auto dos=(const IMAGE_DOS_HEADER*)g_base;
    const auto nt=(const IMAGE_NT_HEADERS64*)(g_base+dos->e_lfanew);
    contact_owner::Source owners{copy,nullptr,(uintptr_t)g_base,nt->OptionalHeader.SizeOfImage,request.player};
    batch->source={copy,nullptr,contact_owner::classify,&owners,terrain,
        {(uintptr_t)g_base+0x339c040,(uintptr_t)g_base+0x339c038,(uintptr_t)g_base+0x112a468},8};
    static thread_local segment_query::Scratch scratch;
    acquiring=true;
    batch->acquire((segment_query::Function)original,manager,scratch);
    acquiring=false;
    uintptr_t after=0;
    if(!copy(nullptr,(uintptr_t)g_base+0x339bcc0,&after,sizeof after)||after!=terrain||fp::heroPtr()!=hero){
        batch->complete=false;batch->status=contact_capture::Status::Changed;
    }
    if(batch->complete)++captures;else ++failed;
    service.finish(request,nowNs(),std::move(batch));
}
static int hook(u8 *manager,unsigned flags,unsigned count,const float *rays,
                const void *filter,u8 **heads,unsigned capacity,u8 *storage){
    const auto saved=callerAddress;callerAddress=(uintptr_t)__builtin_return_address(0);
    const auto next=observer&&!acquiring?observer:original;
    const int result=next(manager,flags,count,rays,filter,heads,capacity,storage);
    acquire(manager,flags,count,filter,capacity,result);
    callerAddress=saved;return result;
}
static bool install(){
    if(original)return true;
    static const u8 signature[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    if(memcmp(g_base+0x593cf0,signature,sizeof signature)){
        logf("CONTACT: unsupported native query signature; feature and observer inactive");return false;
    }
    const auto status=MH_CreateHook(g_base+0x593cf0,(void*)hook,(void**)&original);
    logf("CONTACT: shared native query hook %s; no acquisition without an enabled body request",MH_StatusToString(status));
    if(status!=MH_OK)original=nullptr;return original!=nullptr;
}
static void init(){
    wchar_t ini[MAX_PATH];swprintf(ini,MAX_PATH,L"%ls\\gotvr.ini",g_dir);
    const bool hands=GetPrivateProfileIntW(L"gotvr",L"hand_collisions",0,ini)!=0;
    const bool weapons=GetPrivateProfileIntW(L"gotvr",L"weapon_collisions",0,ini)!=0;
    const bool available=(hands||weapons)&&!g_playFlat&&g_cfg.xr==4&&install();
    contact_control::hands=available&&hands;contact_control::weapons=available&&weapons;
    enabled=available;
    if(hands||weapons)logf("CONTACT: requested hands %d, weapons %d; %s (settings unchanged)",
        hands,weapons,available?"adapter ready; impact haptics follow accepted contacts":"inactive in this mode or unsupported native query");
}
static void poll(){ // worker only
    if(!enabled.load(std::memory_order_relaxed))return;
    service.prepare();static u64 at=0;const u64 now=GetTickCount64();
    if(now-at<5000)return;at=now;
    logf("CONTACT/5s: stage %u requests %llu captured %llu failed %llu missing %llu solved %llu moved %llu refused %llu",
        contact_control::stage.load(),(unsigned long long)contact_control::requests.load(),
        (unsigned long long)captures.load(),(unsigned long long)failed.load(),
        (unsigned long long)contact_control::missing.load(),(unsigned long long)contact_control::solved.load(),
        (unsigned long long)contact_control::moved.load(),(unsigned long long)contact_control::refused.load());
}
}
