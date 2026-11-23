// Native lifecycle callbacks observe ownership only. No input, action or time
// writes. The immutable pose/reach consumers use a short-lived publication.
namespace prologue_targeting_game {
static SRWLOCK lock=SRWLOCK_INIT;
static prologue_targeting::Watch watch;
static uint64_t serial=0,published=0;
static thread_local uintptr_t scriptContext=0;
static bool read(uintptr_t p,void *out,size_t bytes){return gv_safe_copy(out,(const void*)p,bytes);}
static prologue_targeting::Frame frame(){return {(uintptr_t)fp::heroPtr(),fp::rigEpoch.load(),fp::rigKind.load(),GetTickCount64(),g_playFlat};}
static bool playable(){
    return tutorial_time_trace::hookMask()==tutorial_time_trace::ExpectedHooks &&
        !g_playFlat && fp::on && !g_flatRender.load() && ui::worldMode.load()==2 &&
        !ui::pausedTick.load() && !ui::loadingTick.load() && !ui::camCut.load() &&
        !g_gameCamView.load() && !vrin::trainingCinematic() && !activityBody() &&
        S && S->poseValid && hostFresh();
}
static uintptr_t enterScript(uintptr_t context,uint32_t caller){
    const auto previous=scriptContext;
    scriptContext=!g_playFlat && caller==0x712080?context:0;return previous;
}
static void leaveScript(uintptr_t previous){scriptContext=previous;}
static prologue_targeting::Creation beforeCreate(uintptr_t manager,const float *values){
    if(g_playFlat || !scriptContext || manager!=(uintptr_t)g_base+prologue_targeting::timeManagerRva)return {};
    prologue_targeting::Node n{};
    if(!gv_safe_copy(n.values,values,sizeof n.values)||!prologue_targeting::frozen(n))return {};
    return prologue_targeting::beforeCreate((uintptr_t)g_base,scriptContext,frame(),read);
}
static void created(uintptr_t manager,const prologue_targeting::Creation &before,int token){
    if(!before.valid || manager!=(uintptr_t)g_base+prologue_targeting::timeManagerRva)return;
    AcquireSRWLockExclusive(&lock);
    if(watch.created((uintptr_t)g_base,before,frame(),token,read)){if(!++serial)++serial;published=0;}
    ReleaseSRWLockExclusive(&lock);
}
static void unlink(uintptr_t manager,uintptr_t node){
    if(manager!=(uintptr_t)g_base+prologue_targeting::timeManagerRva)return;
    AcquireSRWLockExclusive(&lock);
    if(node && node==watch.node){watch.reset();published=0;}
    ReleaseSRWLockExclusive(&lock);
}
static void reset(uintptr_t manager){
    if(manager!=(uintptr_t)g_base+prologue_targeting::timeManagerRva)return;
    AcquireSRWLockExclusive(&lock);watch.reset();published=0;ReleaseSRWLockExclusive(&lock);
}
static void tick(){
    if(GetCurrentThreadId()!=t_tick.load() || g_freezeNow.load())return;
    const auto current=frame();float dt=1.f;
    const bool frozen=gv_safe_copy(&dt,g_base+RVA_CLOCK+8,sizeof dt)&&dt==0.f;
    const bool allowed=frozen&&playable();
    AcquireSRWLockExclusive(&lock);
    const bool live=watch.node && watch.refresh((uintptr_t)g_base,current,read);
    const auto previous=published,newValue=live&&allowed?serial:0;published=newValue;
    ReleaseSRWLockExclusive(&lock);
    if(previous!=newValue)logf("PROLOGUE TARGETING: frozen lesson %s (native time and movement unchanged)",newValue?"active":"inactive");
}
static uint64_t generation(){
    if(!playable())return 0;
    const auto current=frame();AcquireSRWLockShared(&lock);
    const auto value=published&&watch.eligible(current)?published:0;
    ReleaseSRWLockShared(&lock);return value;
}
}
