// Native lifecycle callbacks observe ownership only. No input, action or time
// writes. The immutable pose/reach consumers use a short-lived publication.
namespace prologue_targeting_game {
static SRWLOCK lock=SRWLOCK_INIT;
static prologue_targeting::Watch watch;
static uint64_t serial=0,published=0;
// 29 Nov (owner, 27 and 29 Nov, the kunai's introduction: "time slows, much like the other time slow in the prologue. The body still isn't animating
// in this scene - we need it to work for all frozen time scenes that are like this tutorial scene"; "the section is unpassable as is"). The watch
// above knows ONE script (the targeting lesson's task key); the kunai scene stops the clock from another. A frozen SCENE is any stretch in which
// the game's own clock stands still (dt 0) for sceneHoldMs in first-person play (playable(): not paused, loading, a menu, a cutscene or a scripted
// body). The body and the katana are refreshed from tracking in both; the lesson's longer reach and its raw-stroke rule stay the lesson's alone
// (exactLesson()). A scene's generation carries sceneBit so it can never be taken for a lesson's.
constexpr uint64_t sceneBit=1ull<<62,sceneHoldMs=250;
static uint64_t sceneSerial=0,scenePublished=0,sceneSince=0,sceneSeenAt=0;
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
    scriptContext=!g_playFlat && caller==GV_RVA(0x712080)?context:0;return previous;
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
    if(allowed){if(!sceneSince)sceneSince=current.now;}else sceneSince=0;
    const bool sceneLive=sceneSince&&current.now>=sceneSince&&current.now-sceneSince>=sceneHoldMs&&prologue_targeting::valid(current);
    const auto scenePrevious=scenePublished;
    if(sceneLive){if(!scenePublished){if(!++sceneSerial)++sceneSerial;scenePublished=sceneSerial|sceneBit;}sceneSeenAt=current.now;}
    else scenePublished=0;
    const auto sceneNow=scenePublished;
    ReleaseSRWLockExclusive(&lock);
    vrin::frozenSceneAt.store(sceneLive?current.now:0);
    if((scenePrevious!=0)!=(sceneNow!=0))logf("FROZEN SCENE: %s%s (the game's clock %s in first-person play; the body and the katana follow your tracking, a kunai goes through the game's own quick-fire; native time and movement unchanged)",sceneNow?"began":"ended",sceneNow&&newValue?" - the targeting lesson":"",sceneNow?"has stood still for 250 ms":"runs again or first person left");
    if(previous!=newValue)logf("PROLOGUE TARGETING: frozen lesson %s (native time and movement unchanged)",newValue?"active":"inactive");
}
// The targeting lesson itself (its exact script): the longer reach and the raw-stroke rule.
static uint64_t exactLesson(){
    if(!playable())return 0;
    const auto current=frame();AcquireSRWLockShared(&lock);
    const auto value=published&&watch.eligible(current)?published:0;
    ReleaseSRWLockShared(&lock);return value;
}
// The lesson, or any frozen scene: the body and the katana are refreshed from tracking.
static uint64_t generation(){
    if(!playable())return 0;
    const auto current=frame();AcquireSRWLockShared(&lock);
    auto value=published&&watch.eligible(current)?published:0;
    if(!value&&scenePublished&&current.now>=sceneSeenAt&&current.now-sceneSeenAt<=prologue_targeting::freshnessMs)value=scenePublished;
    ReleaseSRWLockShared(&lock);return value;
}
}
