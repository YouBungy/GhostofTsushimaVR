// Included after the existing game helpers and before the ordinary worker.
// Native time-owner hooks also identify the exact frozen prologue lesson in VR.
// Recording and flat movement observations still require an explicit request.
#include "tutorial_time_trace.h"
namespace tutorial_time_trace {
using FnCreate=int (*)(u8 *,const float *);
using FnUnlink=void (*)(u8 *,u8 *);
using FnReset=void (*)(u8 *);
using FnScript=void (*)(u8 *,u8 *);
static FnCreate originalCreate=nullptr;
static FnUnlink originalUnlink=nullptr;
static FnReset originalReset=nullptr;
static FnScript originalScript=nullptr;
static std::atomic<uint32_t> hooks{0};
static uint32_t hookMask(){return hooks.load();}
static bool attempted=false; // request worker only
static uint32_t moduleRva(const void *p) {
    const auto a=(uintptr_t)p,b=(uintptr_t)g_base;
    return b && a>=b && a-b<0x4000000u ? (uint32_t)(a-b) : 0;
}
static bool observing(u8 *manager) {
    return tutorial_trace::active() && hooks.load()==ExpectedHooks &&
        manager==g_base+GV_RVA(0x34D8C58);
}
static bool floats(float *to,const void *from,unsigned count) {
    bool valid=gv_safe_copy(to,from,count*sizeof(float));
    if(valid)for(unsigned i=0;i<count;++i)valid=valid&&std::isfinite(to[i]);
    if(!valid)std::memset(to,0,count*sizeof(float));return valid;
}
static Observation begin(uint32_t kind,const void *caller) {
    Observation o{};o.session=tutorial_trace::serial.load();
    o.row.ms=GetTickCount64();o.row.kind=kind;
    if(!sameSession(o.session,o.row.ms)){o.session=0;return o;}
    o.row.owner=(u64)fp::heroPtr();o.row.rig=fp::rigEpoch.load();
    o.row.frame=frameCtr();o.row.epoch=g_renderEpoch.load();
    o.row.words[0]=moduleRva(caller);
    if(kind<=Reset && script.session==o.session){o.row.flags|=Scripted;o.row.sampleAt=script.context;
        o.row.words[1]=script.caller;o.row.words[8]=(u32)script.args;o.row.words[9]=(u32)(script.args>>32);}
    // Small fixed backtrace only at real lifecycle events, never per frame.
    if(kind<=Reset){void *stack[4]{};const auto n=RtlCaptureStackBackTrace(1,4,stack,nullptr);
        o.row.words[3]=n>4?4:n;
        for(u32 i=0;i<o.row.words[3];++i)o.row.words[4+i]=moduleRva(stack[i]);}
    return o;
}
static int create(u8 *manager,const float *values) {
    const auto lesson=prologue_targeting_game::beforeCreate((uintptr_t)manager,values);
    Observation o{};
    if(observing(manager)){o=begin(Create,__builtin_return_address(0));
        if(o.session && floats(o.row.data,values,4))o.row.flags|=ArgsValid;}
    const int token=originalCreate(manager,values);
    prologue_targeting_game::created((uintptr_t)manager,lesson,token);
    if(o.session){o.row.id=(uint32_t)token;
        // The native insertion returns a token; associate its new head only
        // when both token and global ownership match. A failed read stays absent.
        u8 *node=nullptr;NativeNodePrefix n{};
        if(gv_safe_copy(&node,manager,sizeof node) && node && gv_safe_copy(&n,node,sizeof n) &&
            !n.actor && n.token==(uint32_t)token)nodeFields(o,n,(u64)node);
        publish(o);}
    return token;
}
static void unlink(u8 *manager,u8 *node) {
    prologue_targeting_game::unlink((uintptr_t)manager,(uintptr_t)node);
    Observation o{};
    if(observing(manager)){NativeNodePrefix n{};
        // The manager's all-node list also contains actor-local scales; only
        // ownerless nodes contribute to the global channel investigated here.
        if(node && gv_safe_copy(&n,node,sizeof n) && !n.actor){
            o=begin(Unlink,__builtin_return_address(0));if(o.session)nodeFields(o,n,(u64)node);}}
    originalUnlink(manager,node);
    if(o.session)publish(o);
}
static void reset(u8 *manager) {
    prologue_targeting_game::reset((uintptr_t)manager);
    Observation o{};if(observing(manager))o=begin(Reset,__builtin_return_address(0));
    originalReset(manager);
    if(o.session)publish(o);
}
static void scripted(u8 *context,u8 *args) {
    const auto previousLesson=prologue_targeting_game::enterScript((uintptr_t)context,moduleRva(__builtin_return_address(0)));
    const ScriptContext previous=script;
    script={};
    if(hooks.load()==ExpectedHooks && tutorial_trace::active()){
        const u32 session=tutorial_trace::serial.load();
        if(sameSession(session,GetTickCount64()))
            script={session,moduleRva(__builtin_return_address(0)),(u64)context,(u64)args};}
    originalScript(context,args);
    prologue_targeting_game::leaveScript(previousLesson);
    script=previous;
}
static uint32_t install() {
    if(attempted)return hooks.load();attempted=true;
    static const Sig signatures[]={
        {"tutorial scale create",GV_RVA(0x9A8AD0),(game_layout::updated ? "48 89 5C 24 08 57 48 83 EC 20 4C 8B 05 F7 49 B4 02" : "48 89 5C 24 08 57 48 83 EC 20 4C 8B 05 D7 01 B3 02")},
        {"tutorial scale unlink",GV_RVA(0x9A8F70),"48 8B 41 08 4C 8D 41 08 48 3B D0 74 10 0F 1F 00"},
        {"tutorial scale reset",GV_RVA(0x9A8E30),"48 8B 51 08 4C 8B C9 48 85 D2 0F 84 21 01 00 00"},
        {"tutorial scale script wrapper",GV_RVA(0xD11AA0),(game_layout::updated ? "40 53 48 83 EC 30 F3 0F 10 42 10 48 8D 0D 80 B2 7D 02" : "40 53 48 83 EC 30 F3 0F 10 42 10 48 8D 0D 5F 6E 7C 02")}
    };
    for(const auto &s:signatures)if(!checkSig(s))return 0;
    void *detours[]={(void*)create,(void*)unlink,(void*)reset,(void*)scripted};
    void **originals[]={(void**)&originalCreate,(void**)&originalUnlink,(void**)&originalReset,(void**)&originalScript};
    unsigned made=0;
    for(;made<4;++made)if(MH_CreateHook(g_base+signatures[made].rva,detours[made],originals[made])!=MH_OK)break;
    if(made!=4){while(made)MH_RemoveHook(g_base+signatures[--made].rva);return 0;}
    uint32_t mask=0;
    // On partial enable, retain the valid trampolines. Callbacks stay dormant
    // unless all four hooks are ready; do not remove a trampoline in flight.
    for(unsigned i=0;i<4;++i)if(MH_EnableHook(g_base+signatures[i].rva)==MH_OK)mask|=1u<<i;
    hooks=mask;return mask;
}

// Flat observers do not install the gameplay katana movement hooks. These
// optional hooks only measure the unchanged native calls in that profile.
using FnMove=u64 (*)(u8 *,u32);
using FnWalk=u64 (*)(u8 *);
using FnDispatch=void (*)(u8 *);
static FnMove originalMove=nullptr;
static FnWalk originalWalk=nullptr;
static FnDispatch originalDispatch=nullptr;
static std::atomic<uint32_t> moveHooks{0};
static uint32_t moveHookMask(){return moveHooks.load();}
static bool moveAttempted=false;
static SRWLOCK rateLock=SRWLOCK_INIT;
static uint32_t rateSession=0;
static uint64_t rateAt[3]{};
static bool movementSample(unsigned path,uint32_t session,uint64_t now,bool *first=nullptr) {
    if(!sameSession(session,now) || !TryAcquireSRWLockExclusive(&rateLock))return false;
    bool take=false;
    if(sameSession(session,now)){
        if(rateSession!=session){rateSession=session;rateAt[0]=rateAt[1]=rateAt[2]=0;}
        if(!rateAt[path] || (now>=rateAt[path] && now-rateAt[path]>=100)){if(first)*first=!rateAt[path];rateAt[path]=now;take=true;}}
    ReleaseSRWLockExclusive(&rateLock);return take;
}
static bool sameActor(const Observation &o) {
    return o.row.owner==(u64)fp::heroPtr() && o.row.rig==fp::rigEpoch.load() && o.row.epoch==g_renderEpoch.load();
}
static bool actorFields(Observation &o,u8 *hero,unsigned pending,unsigned position) {
    const bool a=floats(o.row.data+pending,hero+0x200,3),b=floats(o.row.data+position,hero+0x220,3);
    if(!a||!b){std::memset(o.row.data+pending,0,12);std::memset(o.row.data+position,0,12);}
    return a&&b;
}
static u64 move(u8 *request,u32 flags) {
    Observation o{};u8 *hero=nullptr;
    if(g_playFlat && moveHooks.load()==ExpectedMoveHooks && tutorial_trace::active() && request &&
        gv_safe_copy(&hero,request,sizeof hero) && hero && hero==fp::heroPtr()){
        const u32 session=tutorial_trace::serial.load();const u64 now=GetTickCount64();
        if(movementSample(0,session,now)){o=begin(Move,__builtin_return_address(0));
            if(o.session!=session)o.session=0;
            if(o.session){o.row.object=(u64)request;o.row.flags=1;o.row.words[1]=flags;o.row.words[2]=g_jinMode.load();
                if(floats(o.row.data+2,request+0x20,3))o.row.flags|=2;
                if(actorFields(o,hero,5,11))o.row.flags|=4;
                if(floats(o.row.data,g_base+RVA_CLOCK+8,1))o.row.flags|=16;
                const float park=g_flatParkCm.load();if(std::isfinite(park)){o.row.data[17]=park;o.row.flags|=64;}}}}
    const u64 result=originalMove(request,flags);
    if(o.session){o.row.id=result;
        if(sameActor(o)){
            if(actorFields(o,hero,8,14))o.row.flags|=8;
            if(floats(o.row.data+1,g_base+RVA_CLOCK+8,1))o.row.flags|=32;
        }else o.row.flags|=256;
        publish(o);}
    return result;
}
static bool walkFields(u8 *motion,Observation &o,bool after) {
    int state=0,selector=0;float magnitude=0,heading=0,fallback=0,target=0;
    const bool ok=gv_safe_copy(&state,motion+0x60,4)&&gv_safe_copy(&selector,motion+0x168,4)&&
        floats(&magnitude,motion+0x11c,1)&&floats(&heading,motion+0x110,1)&&
        floats(&fallback,motion+0x118,1)&&floats(&target,motion+0x178,1);
    if(ok){o.row.words[after?2:1]=(u32)state;o.row.words[after?4:3]=(u32)selector;
        o.row.data[after?3:2]=magnitude;o.row.data[after?5:4]=heading;
        o.row.data[after?7:6]=fallback;o.row.data[after?9:8]=target;}
    return ok;
}
static u64 walk(u8 *motion) {
    Observation o{};u8 *hero=nullptr;
    if(g_playFlat && moveHooks.load()==ExpectedMoveHooks && tutorial_trace::active() && motion &&
        gv_safe_copy(&hero,motion+0x38,sizeof hero)&&hero && hero==fp::heroPtr()){
        const u32 session=tutorial_trace::serial.load();const u64 now=GetTickCount64();
        if(movementSample(1,session,now)){o=begin(Walk,__builtin_return_address(0));
            if(o.session!=session)o.session=0;
            if(o.session){o.row.object=(u64)motion;o.row.flags=1;o.row.words[5]=g_jinMode.load();
                if(walkFields(motion,o,false))o.row.flags|=2;
                if(floats(o.row.data,g_base+RVA_CLOCK+8,1))o.row.flags|=16;
                const float park=g_flatParkCm.load();if(std::isfinite(park)){o.row.data[10]=park;o.row.flags|=64;}}}}
    const u64 result=originalWalk(motion);
    if(o.session){o.row.id=result;
        if(sameActor(o)){
            if(walkFields(motion,o,true))o.row.flags|=4;
            if(floats(o.row.data+1,g_base+RVA_CLOCK+8,1))o.row.flags|=32;
        }else o.row.flags|=256;
        publish(o);}
    return result;
}
// Native 88B720 receives the motion-manager's +28 interface; +20 is its hero.
// Kind13: clocks +8/+18/+28 before data[0..2] bits2/4/8, after
// data[3..5] bits16/32/64; gate +6B2 before word1 bit128, after word2
// bit512. Bit256 excludes actor/epoch changes. id=interface, object=manager.
static void dispatchFields(Observation &o,u8 *hero,bool after) {
    static const unsigned offsets[]={8,0x18,0x28};
    for(unsigned i=0;i<3;++i)if(floats(o.row.data+(after?3:0)+i,g_base+RVA_CLOCK+offsets[i],1))o.row.flags|=1u<<(i+(after?4:1));
    u8 gate=0;const auto p=(uintptr_t)hero;
    if(p&&p<=UINTPTR_MAX-0x6b2&&gv_safe_copy(&gate,(const void*)(p+0x6b2),1)){o.row.words[after?2:1]=gate;o.row.flags|=after?512u:128u;}
}
static void dispatch(u8 *iface) {
    Observation o{};u8 *hero=nullptr,*owner=nullptr;const auto p=(uintptr_t)iface;
    if(g_playFlat&&moveHooks.load()==ExpectedMoveHooks&&tutorial_trace::active()&&p>=0x28&&p<=UINTPTR_MAX-0x20-7&&
       (hero=fp::heroPtr())&&gv_safe_copy(&owner,(const void*)(p+0x20),8)&&owner==hero){
        const u32 session=tutorial_trace::serial.load();const u64 now=GetTickCount64();bool first=false;
        if(movementSample(2,session,now,&first)){o=begin(Dispatch,__builtin_return_address(0));
            if(o.session!=session||o.row.owner!=(u64)hero)o.session=0;
            if(o.session){o.row.flags=1;o.row.id=p;o.row.object=p-0x28;dispatchFields(o,hero,false);
                if(first){void *stack[4]{};const auto n=RtlCaptureStackBackTrace(1,4,stack,nullptr);o.row.words[3]=n>4?4:n;
                    for(u32 i=0;i<o.row.words[3];++i)o.row.words[4+i]=moduleRva(stack[i]);}}}}
    originalDispatch(iface);
    if(o.session){if(sameActor(o)&&gv_safe_copy(&owner,(const void*)(p+0x20),8)&&owner==hero)dispatchFields(o,hero,true);
        else o.row.flags|=256;publish(o);}
}
static uint32_t installMovement() {
    if(!g_playFlat)return 0; // Do not stack these on the VR gameplay detours.
    if(moveAttempted)return moveHooks.load();moveAttempted=true;
    static const Sig signatures[]={
        {"tutorial native movement request",GV_RVA(0x6A1620),"48 8B C4 48 89 58 10 48 89 70 18 48 89 78 20"},
        {"tutorial native walking input",GV_RVA(0xC17050),"40 53 48 83 EC 30 80 B9 0C 01 00 00 00 48 8D 99 60 01 00 00"},
        {"tutorial native movement dispatch",GV_RVA(0x88B720),"48 83 EC 28 48 8B 41 20 48 85 C0 74 0D 80 B8 B2 06 00 00 00 0F 85 A0 00 00 00"}
    };
    for(const auto &s:signatures)if(!checkSig(s))return 0;
    void *detours[]={(void*)move,(void*)walk,(void*)dispatch};void **originals[]={(void**)&originalMove,(void**)&originalWalk,(void**)&originalDispatch};
    unsigned made=0;
    for(;made<3;++made)if(MH_CreateHook(g_base+signatures[made].rva,detours[made],originals[made])!=MH_OK)break;
    if(made!=3){while(made)MH_RemoveHook(g_base+signatures[--made].rva);return 0;}
    uint32_t mask=0;for(unsigned i=0;i<3;++i)if(MH_EnableHook(g_base+signatures[i].rva)==MH_OK)mask|=1u<<i;
    moveHooks=mask;return mask;
}
}
