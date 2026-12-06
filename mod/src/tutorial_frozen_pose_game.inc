// Included inside fp, after hideInPose and before hAnimJob. Scope ownership is
// supplied by prologue_targeting_game; this module never changes native time.
namespace frozen_render_pose {
static SRWLOCK lock=SRWLOCK_INIT;
static tutorial_frozen_pose::Cache<JOINT_CAP> cache;
static std::atomic<uint64_t> trackingProducer{0};
static std::atomic<uint32_t> trackingEpoch{0};
static std::atomic<int64_t> trackingTime{0};
using Register=void(*)(u8*,u8*,u8*,unsigned char);
static Register original=nullptr;
static thread_local bool entering=false;
static uint64_t loggedGeneration=0;
#include "tutorial_frozen_blade_game.inc"

static void capture(u8 *nd,float *pose,int count,int head){
    if(g_playFlat||g_cfg.xr!=4||count!=655||head<0||head>=count||
       !nd||nd!=node||nd!=heroPtr()||!pose||!readable(pose,size_t(count)*64))return;
    if(!TryAcquireSRWLockExclusive(&lock))return;
    cache.capture(rigOwner(nd,count),g_renderEpoch.load(),g_simTicks.load(),pose,
                  unsigned(count),unsigned(head));
    ReleaseSRWLockExclusive(&lock);
}
// Record only our final pose. A native callback that merely copies it is not
// evidence of authored animation, even if an unrelated path showed the head.
static void written(u8 *nd,const float *pose,int count){
    if(g_playFlat||g_cfg.xr!=4||count!=655||!nd||nd!=node||nd!=heroPtr()||
       !pose||!readable(pose,size_t(count)*64)||!TryAcquireSRWLockExclusive(&lock))return;
    cache.written(rigOwner(nd,count),g_renderEpoch.load(),pose,unsigned(count));
    ReleaseSRWLockExclusive(&lock);
}
// Called only immediately after the existing coherent ArmPub publication.
static void trackingPublished(uint32_t epoch,int64_t sampleTime){
    trackingTime.store(sampleTime,std::memory_order_relaxed);
    trackingEpoch.store(epoch,std::memory_order_relaxed);
    trackingProducer.store(g_simTicks.load(),std::memory_order_release);
}
// 22 Nov, second headset run: both hooks installed and the lesson was active for 7 s, yet neither "refreshed" nor "not
// refreshed" was ever logged and HEIGHT/s showed Jin's pose last read 27 .. 294 frames ago - the refresh left through one of
// its silent gates every time. Two changes: (1) the body is refreshed at the START of the game tick, on the tick thread, after
// this tick's controller tracking is published and before the game gathers anything to draw (the place the blade update already
// used) - it no longer depends on which thread registers Jin's palette; (2) no gate is silent any more: each reason is logged
// once per lesson.
static uint64_t whyGeneration=0;static int whyLast=-1,whyLines=0;
static void refused(uint64_t generation,int why,const char *text){
    if(whyGeneration!=generation){whyGeneration=generation;whyLast=-1;whyLines=0;}
    if(whyLast!=why&&whyLines<12){whyLast=why;++whyLines;
        logf("PROLOGUE TARGETING VRIK: generation %llu not refreshed - %s",(unsigned long long)generation,text);}
}
static bool applyHero(u8 *nd,uint64_t generation,const char *where,bool early){
    const uint64_t producer=g_simTicks.load();const uint32_t epoch=g_renderEpoch.load();
    if(!producer||trackingProducer.load(std::memory_order_acquire)!=producer||trackingEpoch.load()!=epoch){refused(generation,1,"no controller tracking published for this producer tick");return false;}
    HidePub hidden{};
    if(!hideSnapshot(hidden)||hidden.node!=nd||hidden.head<0||hidden.target<0||
       uint32_t(frameCtr()-hideFrame.load())>2){refused(generation,2,"first person's head-hiding publication is missing or older than 2 frames");return false;}
    const int slot=*(const signed char*)(nd+0x2da);
    if(slot<0||slot>1){refused(generation,3,"Jin has no current pose slot");return false;}
    float *pose=*(float**)(nd+0x508+size_t(slot)*0x18);
    const int count=*(int*)(nd+0x510+size_t(slot)*0x18);
    if(count!=655||nJ!=count||hidden.head>=count||hidden.target>=count||
       !pose||!readable(pose,size_t(count)*64)){refused(generation,4,"the current pose buffer is not the 655-joint adult pose");return false;}
    ArmPub ap{};AcquireSRWLockShared(&apubLock);
    const int index=apubIdx.load(std::memory_order_acquire);if(index>=0)ap=apub[index];
    ReleaseSRWLockShared(&apubLock);
    SwordPub sword{};
    if(index<0||!ap.ref.ok||!ap.sourceTime||ap.sourceTime!=trackingTime.load()||
       !ap.sourceGripMask||(!ap.ok[0]&&!ap.ok[1])||swordSnapshot(sword)<0||
       !sword.owner.matches(rigOwner(nd,count))){refused(generation,5,"no arm solve from this tick's tracking sample, or the sword publication is another rig's");return false;}
    if(!TryAcquireSRWLockExclusive(&lock))return false;
    bool report=false,noCache=false,applied=false;
    if(prologue_targeting_game::generation()==generation&&
       cache.restore(rigOwner(nd,count),epoch,producer,generation,pose,unsigned(count))){
        const float *priorNative=g_animPose;const int priorCount=g_animCnt;
        for(const auto &entry:cache.entries)if(entry.buffer==pose&&entry.count==unsigned(count)){
            g_animPose=entry.native;g_animCnt=count;break;
        }
        hideInPose(nd,pose);
        g_animPose=priorNative;g_animCnt=priorCount;
        headwear::after((uintptr_t)nd,pose,rigEpoch.load(),frameCtr());
        cache.written(rigOwner(nd,count),epoch,pose,unsigned(count));
        applied=true;
        if(loggedGeneration!=generation){loggedGeneration=generation;report=true;}
    }
    else if(prologue_targeting_game::generation()==generation&&!(cache.applied&&producer<=cache.appliedProducer)){
        bool nativeFresh=false;for(const auto &entry:cache.entries)if(entry.sequence&&entry.producer>=producer)nativeFresh=true;
        noCache=!nativeFresh;   // fresh native animation owning this producer is the normal case, not a refusal
    }
    ReleaseSRWLockExclusive(&lock);
    if(noCache)refused(generation,6,"no authored pose is cached for this pose buffer (the animation job has not been seen on it)");
    if(report)logf("PROLOGUE TARGETING VRIK: generation %llu producer %llu current slot %d refreshed from native pose (%s)",
                   (unsigned long long)generation,(unsigned long long)producer,slot,where);
    return applied;   // the pose was rewritten this tick (the blade's place is remade from it)
}
// The palette-registration path: kept for the case that the game registers Jin's palette on the tick thread.
static void refresh(u8 *binding){
    if(vrin::manualThird()||g_playFlat||g_cfg.xr!=4||g_freezeNow.load()||g_zPhase.load()>0||
       g_flatRender.load()||!activeNow||activityBody()||!binding||!readable(binding,0x70))return;
    const uint64_t generation=prologue_targeting_game::generation();if(!generation)return;
    // A later pass can revisit a binding after an earlier call already queued
    // its CPU pose. Never edit that buffer after native skin workers may read it.
    if(!readable(g_base+RVA_FRAMECTR,sizeof(u32))||
       *(const u32*)(binding+0x18)==*(const volatile u32*)(g_base+RVA_FRAMECTR))return;
    u8 *nd=*(u8**)(binding+0x68);
    if(!nd||nd!=node||nd!=heroPtr()||!readable(nd,0x530)||rigKind.load()!=655)return;
    if(GetCurrentThreadId()!=t_tick.load()){
        static std::atomic<uint64_t> toldGeneration{0};
        if(toldGeneration.exchange(generation)!=generation)
            logf("PROLOGUE TARGETING VRIK: generation %llu - Jin's palette is registered on thread %lu, not the game tick thread %lu; the body is refreshed at the start of the tick instead",
                 (unsigned long long)generation,(unsigned long)GetCurrentThreadId(),(unsigned long)t_tick.load());
        return;
    }
    applyHero(nd,generation,"palette registration",false);
}
// The start of the game tick (runNativeGameTick, before the game's own tick), on the tick thread.
static bool refreshTick(){
    if(GetCurrentThreadId()!=t_tick.load()||g_playFlat||g_cfg.xr!=4)return false;
    const uint64_t generation=prologue_targeting_game::generation();if(!generation)return false;
    if(g_freezeNow.load()){refused(generation,10,"this is the mod's own frozen right-eye tick");return false;}
    if(g_zPhase.load()>0){refused(generation,11,"the right eye's render is in progress at the start of the tick");return false;}
    if(g_flatRender.load()||!activeNow||activityBody()){refused(generation,12,"first person is not active (flat picture, or a scripted activity owns the body)");return false;}
    u8 *nd=node;
    if(!nd||nd!=heroPtr()||!readable(nd,0x530)||rigKind.load()!=655){refused(generation,13,"the hero is not the adult 655-joint rig the first person holds");return false;}
    // The coming tick's frame id for this call (gotvr.cpp frameCtr): 2 ahead while one tick renders an eye pair, else 1.
    struct Ahead{Ahead(u32 n){g_frameAheadThread.store(GetCurrentThreadId());g_frameAhead.store(n);}~Ahead(){g_frameAhead.store(0);}}
        ahead(g_zSF&&g_zVirt&&g_zPhase.load()>=0?2u:1u);
    return applyHero(nd,generation,"tick start",true);
}
static void registered(u8 *scene,u8 *binding,u8 *mesh,unsigned char moving){
    if(!entering){entering=true;refresh(binding);entering=false;}
    // Native owns queue insertion, ready publication, GPU allocation and the
    // current/previous palette swap. Never substitute a transient binding.
    original(scene,binding,mesh,moving);
}
// Every tick: where the katana gadget is (and the mod's own hanging of it on the hand joint). In the frozen lesson: the
// body first, then the katana's place from the pose just written (the same tick, no one-tick lag).
static void tickStart(){
    if(vrin::manualThird()){
        if(casePolicy.overridden || casePolicy.presentation || beltHandoff.pending())katanaTick(true);
        swd::drainCosmeticBladeGesture();
        return;
    }
    katanaTick();
    swd::drainCosmeticBladeGesture();
    const bool applied=refreshTick();lessonBlade(applied);
}
static void install(){
    if(g_playFlat||g_cfg.xr!=4)return;
    installBladeSetter();
    // 59F720 begins 40 53 (push rbx with a redundant REX prefix): the 22 Nov build left the 40 out and the hook was refused.
    const u8 sig[]={0x40,0x53,0x56,0x57,0x48,0x83,0xec,0x30,0x41,0x0f,0xb6,0xf9,0x48,0x8b,0xda,0x48,0x8b,0xf1};
    if(memcmp(g_base+GV_RVA(0x59f720),sig,sizeof sig)){logf("TARGETING VRIK: palette registration signature mismatch; unchanged");return;}
    const auto status=MH_CreateHook(g_base+GV_RVA(0x59f720),(void*)registered,(void**)&original);
    logf("TARGETING VRIK: frozen lesson palette hook %s, native attachment setter %s",MH_StatusToString(status),bladeSetLocal?"found":"NOT found");
}
}
