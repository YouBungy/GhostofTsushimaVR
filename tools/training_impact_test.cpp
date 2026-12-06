#include "training_impact.h"
#include "training_presentation.h"
#include "training_approach.h"
#include "training_walk.h"
#include "training_lifecycle.h"
#include "training_stroke.h"
#include "melee.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using u64=uint64_t;using u8=uint8_t;
static void check(bool result,const char* label){if(!result){std::fprintf(stderr,"FAIL %s\n",label);std::exit(1);}}
static u64 tick=1000;static u64 GetTickCount64(){return tick;}
static int thread=7;static unsigned GetCurrentThreadId(){return thread;}
static std::atomic<int> t_tick{7};namespace fp{static std::atomic<int> rigKind{634};}
namespace vrin{static std::atomic<u64> nForced{5};}
static int lock;static void AcquireSRWLockShared(int*){}static void ReleaseSRWLockShared(int*){}
static void AcquireSRWLockExclusive(int*){}static void ReleaseSRWLockExclusive(int*){}
static bool gv_safe_copy(void*d,const void*s,size_t n){if(!s)return false;std::memcpy(d,s,n);return true;}
alignas(16) static u8 hero[0xa10],combat[0xf10],weapon[0x900],otherWeapon[0x900],token[0x80],result[0x270],otherResult[0x270],clip[0xc70];
template<class T>static void put(u8*p,size_t off,T v){std::memcpy(p+off,&v,sizeof v);}
template<class T>static T get(u8*p,size_t off){T v;std::memcpy(&v,p+off,sizeof v);return v;}
static training_thrust::Context owner{(uintptr_t)hero,23,true},inputOwner;
static auto context(){return owner;}
static auto lifecyclePlan(training_thrust::Context c){
    return training_lifecycle::readPlan(c,[](uintptr_t address,void* value,size_t length){
        return gv_safe_copy(value,reinterpret_cast<const void*>(address),length);
    });
}
static u64 inputSerial=5,inputDeniedSerial=0,inputStroke=990;static int inputKind=0;static training_contact::Gate contactGate;static training_lifecycle::Trace lifecycle;
#include "training_impact_game.inc"
static training_impact::Time sample;
static int calls,dispatches,fallback,blocked;
static bool veto=false,nativeIntermediate=false,nativeTransient=false;static bool commitGuard=false;
static bool sameTickLoop=false,revisedInScript=false;
static training_impact::Time* timing(u8*input,training_impact::Time*out){check(input==clip,"own clock");*out=sample;return out;}
static void game(u8*actor){
    ++calls;
    if(!actor||veto||get<int>(actor,0xef8)!=sample.clip||sample.position<get<float>(actor,0xefc)){++fallback;return;}
    restoreMarker(actor);
    check(get<float>(actor,0xefc)==.75f,"authored time restored before native transition");
    if(lifecyclePlan(owner).code>1){++blocked;
        if(commitGuard){put(actor,0x500,4);observeMarkerTransition(actor,4);}
        return;}
    if(nativeIntermediate&&get<int>(actor,0x500)==1){
        put(actor,0x500,3);
        if(revisedInScript)put(result,0x28,9);
        observeMarkerTransition(actor,3);
        if(sameTickLoop)game(actor);
        return;
    }
    ++dispatches;put(actor,0x500,4);
    observeMarkerTransition(actor,4);
    if(nativeTransient)put(actor,0x500,2);
}
static void reset(int kind,int code,bool touch=true){
    tick=1000;owner={(uintptr_t)hero,23,true};inputOwner=owner;fp::rigKind=634;thread=7;
    vrin::nForced=inputSerial=typedSerial=5;markerSerial=0;impactPlan={};impactChoices={};contactGate={};
    calls=dispatches=fallback=blocked=0;veto=nativeIntermediate=nativeTransient=commitGuard=false;
    sameTickLoop=revisedInScript=false;put(combat,0xa10,uintptr_t(0));
    selectedImpact={};launchedClock={};inputKind=kind;inputStroke=990;inputDeniedSerial=0;
    liveMarker=nullptr;originalImpactDriver=game;readImpactClip=timing;
    put(hero,0x9c8,(uintptr_t)combat);put(combat,0x28,(uintptr_t)hero);put(combat,0x570,(uintptr_t)weapon);
    put(weapon,0x5a8,(uintptr_t)combat);put(weapon,0x678,(uintptr_t)result);put(combat,0x510,(uintptr_t)token);
    put(token,0x30,0);put(token,0x38,uintptr_t(0x11200));put(result,0x28,code);
    put(clip,0xc60,5);put(combat,0xea0,(uintptr_t)clip);put(combat,0x500,2);put(combat,0xef8,3);put(combat,0xefc,.75f);sample={3,.25f};
    lifecycle={};lifecycle.input(owner,tick,inputSerial,kind,lifecyclePlan(owner));
    if(touch)check(contactGate.arm(owner,tick,0x11200,990,5,kind),"physical contact");
    PlanWrite writer(combat,(uintptr_t)token,result);wroteOutcome(result,code);
}
alignas(16) static u8 entry[0x990],defn[0x40],otherDef[0x40],entryParams[0x40],token2[0x80];
static void nativeFields(int code,u64 action){
    put(entry,0,(uintptr_t)token);put(entry,8,(uintptr_t)weapon);put(entry,0x10,(uintptr_t)entryParams);
    put(entry,0x20,(uintptr_t)defn);put(entry,0x980,(uintptr_t)result);put(defn,0x18,action);
    put(clip,0x28,(uintptr_t)defn);put(clip,0x38,(uintptr_t)hero);
    put(combat,0x578,(uintptr_t)entryParams);put(combat,0x580,(uintptr_t)defn);
    put(result,0x28,code);put(result,0x258,0); // The original transition owns the result before final impact.
}
static void entered(int code,u64 action,int mode=0){
    nativeFields(code,action);
    put(combat,0x500,-1);
    auto before=beforeImpactSelection(combat,0,entry);
    if(mode==1)put(weapon,0x678,(uintptr_t)otherResult);
    if(mode==2)++inputSerial;
    if(mode==3)beforeImpactSelection(combat,0,entry); // reentrant state 0 superseded the outer return
    put(combat,0x500,mode==4?-1:0);
    afterImpactSelection(before,combat);put(combat,0x500,2);
}
static void originalTyped(u64 id){
    lifecycle.launch(owner,tick,inputSerial,id);
    if(training_impact::kindOf(id)==inputKind){typedSerial=inputSerial;lifecycle.noteTyped(id);}
}
static void recoveryMovementCases(){
    constexpr u64 mixer=0x0b7cc655658e2e2eULL;
    constexpr u64 strike[]={0x27432d44357b5e45ULL,0x9600081c23bec5caULL,training_thrust::piercingAction};
    alignas(16) static u8 first[0xc70],second[0xc70],third[0xc70];
    for(int kind=0;kind<3;++kind){
        reset(kind,0);
        nativeFields(0,strike[kind]);originalTyped(strike[kind]);rememberClock(owner,inputSerial,(uintptr_t)clip,strike[kind]);
        contactGate.consumed=true;
        auto launchMixer=[&](u8* action){
            tick+=31;originalTyped(mixer);rememberClock(owner,inputSerial,(uintptr_t)action,mixer);
            put(defn,0x18,mixer);put(action,0x28,(uintptr_t)defn);put(action,0x38,(uintptr_t)hero);
            put(combat,0xea0,(uintptr_t)action);
        };
        launchMixer(first);launchMixer(second);
        check(deliveredAttackMotion(hero),"second mixer following one delivered wooden-sword attack");
        check(!currentClockChain(launchedClock,inputSerial),"successive mixers cannot accelerate or deliver a second hit");
        put(combat,0xea0,(uintptr_t)first);
        check(deliveredAttackMotion(hero),"engine can finish the previous mixer during handoff");
        originalTyped(0xdeadbeef);rememberClock(owner,inputSerial,(uintptr_t)first,0xdeadbeef);
        launchMixer(third);
        check(!deliveredAttackMotion(hero),"intervening reaction ends attack translation ownership");
    }

    alignas(16) u8 req[0xe0],before[sizeof req];
    for(unsigned i=0;i<sizeof req/sizeof(float);++i)put(req,i*4,float(i+1));
    std::memcpy(before,req,sizeof req);
    {
        training_impact::RecoveryMovement recovery(req);
        for(size_t i=0;i<sizeof req;++i){
            const bool planar=(i>=0x20&&i<0x28)||(i>=0x40&&i<0x48)||(i>=0x60&&i<0x68)||(i>=0x80&&i<0x88);
            check(req[i]==(planar?0:before[i]),"only attack-local and attack-world XY are cleared");
        }
        put(req,0xd0,123.f);
    }
    put(before,0xd0,123.f);
    check(!std::memcmp(req,before,sizeof req),"restore all request inputs and retain native output");
}
static void practiceMotionCases() {
    constexpr u64 mixer=0x0b7cc655658e2e2eULL;
    constexpr u64 heavy=0x9600081c23bec5caULL;
    constexpr u64 prep=training_thrust::Tap::startAction;
    for(int kind:{1,2})for(bool landed:{false,true}){
        reset(kind,0,landed);
        const u64 attack=kind==1?heavy:training_thrust::piercingAction;
        originalTyped(prep);rememberClock(owner,inputSerial,100,prep);
        check(ownsPracticeMotion(owner,tick,100,prep,false),"owned heavy or thrust preparation unlocks the stick");
        check(!ownsPracticeMotion(owner,tick,101,prep,false),"another preparation instance has no ownership");
        tick+=kind==1?31:406;
        originalTyped(attack);rememberClock(owner,inputSerial,101,attack);
        contactGate.consumed=landed;
        check(ownsPracticeMotion(owner,tick,101,attack,false),"owned slash and thrust, with or without a hit");
        check(!ownsPracticeMotion(owner,tick,101,attack,true),"a stopped instance cannot keep the camera");
        check(!ownsPracticeMotion({owner.hero,owner.epoch+1,true},tick,101,attack,false),"changed rig");
        check(!ownsPracticeMotion({owner.hero,owner.epoch,false},tick,101,attack,false),"adult or scene");
        for(uintptr_t instance:{102u,103u}){
            originalTyped(mixer);rememberClock(owner,inputSerial,instance,mixer);
            check(ownsPracticeMotion(owner,tick,instance,mixer,false),"contiguous authored follow-through");
            check(!ownsPracticeMotion(owner,tick,instance+1,mixer,false),"shared animation from another action");
        }
        inputDeniedSerial=inputSerial;
        check(!ownsPracticeMotion(owner,tick,103,mixer,false),"denied request cannot override movement");
        inputDeniedSerial=0;
        originalTyped(0xabcdef);rememberClock(owner,inputSerial,104,0xabcdef);
        originalTyped(mixer);rememberClock(owner,inputSerial,105,mixer);
        check(!ownsPracticeMotion(owner,tick,105,mixer,false),"incoming reaction ends ownership");
    }
    reset(0,0);const u64 light=0x27432d44357b5e45ULL;
    originalTyped(light);rememberClock(owner,inputSerial,110,light);
    check(!ownsPracticeMotion(owner,tick,110,light,false),"light attack keeps its existing response");

    float level=140.f;
    for(float animated:{139.f,132.f,120.f,94.f,124.f,139.f}){
        level=training_impact::sampledEyeHeight(true,true,level,animated);
        check(level==140.f,"recorded recovery poses do not take the headset down");
        check(level+20.f-12.f==148.f,"floor elevation and actual headset crouch remain independent");
    }
    check(training_impact::sampledEyeHeight(false,true,140.f,132.f)==132.f,"game resumes its own height on exit");
    check(training_impact::sampledEyeHeight(true,false,169.f,136.f)==136.f,"first child pose cannot inherit a prior height");
}

static void practiceWalkCases() {
    for(int hz:{30,45,72,90,120}){
        const float dt=1.f/hz;
        training_walk::Opening step;
        const training_walk::Intent forward{true,.75f,0.f},neutral{true,0.f,0.f};
        check(!step.prepare(neutral,0,0,120,0,dt,200) &&
              !step.prepare(forward,90,0,120,0,dt,200) &&
              !step.prepare(forward,0,0,-120,0,dt,200) &&
              !step.prepare({true,.075f,0},0,0,120,0,dt,200),
              "no opening at rest, during a strafe, reversal or stick release");
        check(step.prepare(forward,0,0,150,0,dt,200) && step.gain(0.f)==1.f &&
              step.gain(90.f*dt)==1.f && std::fabs(step.gain(900.f*dt)*150.f-200.f)<.001f,
              "opening replaces slowed gait up to native speed and never adds another step");
        training_walk::Gait gait;
        gait.bind(1,2);gait.begin(5);gait.vx=120;gait.sample(5,120,0,100);
        check(!gait.useGait(neutral),"a retained moving sample cannot sustain neutral drift");
        gait.gap(neutral,dt,100);
        check(gait.vx>=0 && gait.vx<120,"neutral input brakes instead of coasting");
        gait.sample(5,gait.vx*.5f,0,100);
        check(gait.useGait(neutral),"native deceleration remains authoritative");
        gait.claimed=gait.practiceClaim=true;gait.begin(5);
        check(gait.claimed&&gait.practiceClaim,"training exit cannot reclaim this tick");
        gait.begin(6);
        check(!gait.claimed&&!gait.practiceClaim,"ordinary walking resumes next tick");
    }
    alignas(16) u8 req[0xe0]{};
    training_impact::WalkTick walk;
    for(int hz:{45,72,90,120}){
        for(unsigned i=0;i<8;++i){
            // Start, accelerate, release to brake, reverse at native speed.
            const float velocity[]={0,17,55,100,74,23,0,-11};
            put(req,0x60,velocity[i]/hz);put(req,0x80,velocity[i]);
            check(walk.observe(18,hz,i,req),"first native walking request");
            {training_impact::RecoveryMovement keep(req,false);
             check(get<float>(req,0x60)==velocity[i]/hz && get<float>(req,0x80)==velocity[i],
                 "native start, acceleration, braking and reversal pass through unchanged");}
            check(walk.observe(18,hz,i,req)==(velocity[i]==0),"one nonzero native walk per simulation tick");
        }
    }
    check(walk.observe(19,120,7,req) && walk.observe(19,121,7,req),"actor or rig replacement begins independent ownership");
}
static void launchedInstanceCases(){
    constexpr u64 h=0x9600081c23bec5caULL,m=0x0b7cc655658e2e2eULL,l=0x27432d44357b5e45ULL;
    alignas(16) static u8 alternate[0xc70];
    for(int v=0;v<15;v++){
        const int kind=v==13?0:1;const u64 typed=kind?h:l;
        reset(kind,0);impactPlan={};impactChoices={};selectedImpact={};
        nativeFields(0,typed);originalTyped(typed);rememberClock(owner,inputSerial,(uintptr_t)clip,typed);
        if(v==1){ // typed object finished; the directly following native mixer now owns the clock
            launchedClock.typed=(uintptr_t)alternate;originalTyped(m);rememberClock(owner,inputSerial,(uintptr_t)clip,m);nativeFields(0,m);
        }
        if(v==2)launchedClock.typed=(uintptr_t)alternate;
        if(v==3)put(clip,0x38,(uintptr_t)token);
        if(v==4)put(combat,0x580,(uintptr_t)otherDef);
        if(v==5)put(token,0x38,(uintptr_t)0x11900);
        if(v==6)originalTyped(0xdeadbeef);
        if(v==7)++owner.epoch;
        if(v==8)tick+=1201;
        if(v==9)++vrin::nForced;
        if(v==10)fp::rigKind=655;
        if(v==11){originalTyped(typed);rememberClock(owner,inputSerial,(uintptr_t)alternate,typed);}
        if(v==12)put(defn,0x18,0xdeadbeefULL);
        put(result,0x258, v==14?1:3);
        check(!deliveredAttackMotion(hero),"no movement correction before a real receiver");
        runImpactDriver(combat);runImpactDriver(combat);
        const bool ok=v<=1||v==13;
        check(dispatches==int(ok)&&markerSerial==(ok?inputSerial:0),"only the exact physical/native single attack reaches the impact");
        if(ok){
            contactGate.consumed=true;put(weapon,0x678,uintptr_t(0));
            check(deliveredAttackMotion(hero),"own follow-through after verified contact even if the script already cleared its result");
            originalTyped(0xdeadbeef);
            check(!deliveredAttackMotion(hero),"a guard, reaction or subsequent action still owns all of its movement");
        }
    }
    reset(1,9);impactPlan={};nativeFields(9,h);originalTyped(h);rememberClock(owner,inputSerial,(uintptr_t)clip,h);
    put(result,0x258,3);commitGuard=true;runImpactDriver(combat);
    check(blocked==1&&!dispatches,"the new clock cannot turn a real guard into damage");
}
static void selectionCases(){
    for(int kind:{0,1,2})for(bool change:{false,true}){
        reset(kind,0);put(result,0x258,3);put(combat,0x500,1);
        nativeIntermediate=sameTickLoop=true;revisedInScript=change;
        runImpactDriver(combat);
        check(dispatches==int(!change)&&get<float>(combat,0xefc)==.75f,
              "phase 3 in the same driver call consumes only the unchanged native outcome once");
    }
    reset(1,0);put(combat,0xa10,uintptr_t(1));
    put(clip,0x840+3*0xb0,717);put(combat,0x9b0,4);
    put(combat,0x590+1*0xb0,717);
    training_impact::Time mapped;int count=0;
    check(contactClock(combat,clip,1,sample,mapped,count)&&mapped.clip==1&&count==4&&mapped.position==sample.position,
          "native paired phase uses the owner's remapped action clip");
    check(contactClock(combat,clip,2,sample,mapped,count)&&mapped.clip==3,
          "next phase switches back to the native action's index");
    put(clip,0x840+3*0xb0,718);
    check(!contactClock(combat,clip,1,sample,mapped,count),"unmapped partner retains its authored timing");
    constexpr u64 L=0x9600081c3d3b541cULL,H=0x9600081c23bec5caULL,P=training_thrust::piercingAction,
        M=0x0b7cc655658e2e2eULL,L2=0x2e0333242868487fULL,L3=0x9600081c3d3b541eULL;
    struct Row{int serial,kind,code,typedDelay,naturalDelay;u64 typed;bool common;};
    const Row rows[]={{4,1,9,0,547,H,true},{5,1,9,-15,563,H,false},{6,1,1,-16,625,H,true},
        {7,2,0,359,703,P,true},{16,0,0,-15,235,L,true},{20,0,0,0,375,L2,false},
        {21,0,0,0,234,L3,false},{25,0,1,16,266,L,true}};
    for(const auto&r:rows){
        reset(r.kind,r.code);impactPlan={};impactChoices={};commitGuard=true;
        const u64 serial=r.serial;vrin::nForced=inputSerial=serial;typedSerial=0;
        const u64 begin=900,physical=1000;tick=begin;lifecycle.input(owner,tick,serial,r.kind,lifecyclePlan(owner));contactGate={};
        const auto bindAt=physical+r.typedDelay;
        const auto first=(bindAt>physical?bindAt:physical);const auto driver=begin+((first-begin+13)/14)*14;
        tick=bindAt;entered(r.code,r.common?M:r.typed);originalTyped(r.typed);if(r.common)originalTyped(M);
        put(result,0x258,3);
        check(contactGate.arm(owner,physical,0x11200,990,serial,r.kind),"real measured contact");
        tick=driver;runImpactDriver(combat);runImpactDriver(combat);
        check(markerSerial==serial&&get<int>(combat,0x500)==4&&dispatches==(r.code<=1)&&blocked==(r.code>1),
              "original Class/Block/Break/receiver choice at first eligible native tick");
        check(driver>=first&&driver-first<14&&driver<physical+r.naturalDelay,"bounded post-selection latency");
        std::printf("replay input %d original touch-to-receiver %d ms; fixture first eligible +%llu ms, native %s\n",
            r.serial,r.naturalDelay,(unsigned long long)(driver-physical),r.code>1?"block":r.code==1?"break":"contact");
    }
    for(int code:{0,1,2,5,7,9,10,11}){
        reset(0,code);impactPlan={};commitGuard=true;originalTyped(L);entered(code,L);put(result,0x258,3);runImpactDriver(combat);
        check(markerSerial==5&&dispatches==(code<=1)&&blocked==(code>1)&&get<int>(result,0x28)==code,"all native decisions preserved");
    }
    for(int n=0;n<31;++n){
        reset(0,0);impactPlan={};originalTyped(L);
        entered(0,L,n<=3?n+1:0);put(result,0x258,3);
        switch(n){
        case 4:put(token,0x38,(uintptr_t)0x11900);break;case 5:inputStroke++;break;
        case 6:inputKind=1;break;case 7:inputDeniedSerial=inputSerial;break;case 8:fp::rigKind=655;break;
        case 9:put(clip,0x28,(uintptr_t)otherDef);break;case 10:put(clip,0x38,(uintptr_t)token);break;
        case 11:put(defn,0x18,H);break;case 12:put(defn,0x18,M);break;
        case 13:put(combat,0x578,(uintptr_t)entry);break;case 14:put(combat,0x580,(uintptr_t)otherDef);break;
        case 15:put(weapon,0x678,(uintptr_t)otherResult);break;case 16:put(combat,0x570,(uintptr_t)otherWeapon);break;
        case 17:beforeImpactSelection(combat,5,entry);break;case 18:originalTyped(L);break;case 19:originalTyped(H);break;
        case 20:originalTyped(M);originalTyped(M);break;case 21:owner.epoch++;break;case 22:contactGate.consumed=true;break;
        case 23:thread=4;break;case 24:tick+=1201;break;case 25:contactGate={};break;case 26:inputSerial++;break;
        case 27:put(token2,0x38,(uintptr_t)0x11200);put(combat,0x510,(uintptr_t)token2);break;
        case 28:vrin::nForced++;break;case 29:owner.training=false;break;case 30:put(combat,0x500,4);break;
        }
        runImpactDriver(combat);
        check(!dispatches&&!blocked&&!markerSerial,"stale/incomplete, defensive, alternate and adult stay on native timeline");
    }
    reset(2,0);impactPlan={};originalTyped(P);entered(0,P);put(result,0x258,3);veto=true;runImpactDriver(combat);
    check(!dispatches&&!markerSerial,"script can veto the new selection path");
    veto=false;++tick;runImpactDriver(combat);check(dispatches==1,"same actual stroke may retry a genuinely busy script");
    reset(0,0);impactPlan={};originalTyped(L);entered(0,L);commitGuard=true;
    for(int phase=0;phase<3;phase++){
        put(result,0x258,phase);runImpactDriver(combat);
        check(!dispatches&&!blocked&&!markerSerial,"mutable damage cannot preempt original native guard");
    }
    put(result,0x28,9);put(result,0x258,3);++tick;runImpactDriver(combat);
    check(blocked==1&&!dispatches&&markerSerial==5,"native guard finalized on a later tick is still a guard");
    reset(0,9);impactPlan={};originalTyped(L);entered(9,L);fp::rigKind=655;sample.position=.8f;
    runImpactDriver(combat);check(blocked==1&&!dispatches&&!markerSerial,"adult naturally reaches authored block at native time");
}
static void practicePresentationCases(){
    namespace p=training_presentation;
    const training_thrust::Context child{19,8,true},adult{19,9,false};
    const u64 prep=training_thrust::Tap::startAction,mixer=0x0b7cc655658e2e2eULL;
    const u64 walk=0x0b7cb6129654475eULL;
    p::Stroke stroke;
    stroke.witness(child,1000,9,1,mixer);
    check(!stroke.active(child,1100,16,mixer,0),"an unowned mixer cannot mask the body");
    stroke.witness(child,1000,9,1,prep);
    check(stroke.active(child,1797,16,mixer,0)==9,"continuation after the native hit");
    check(stroke.active(child,2203,1,walk,0)==9,"the returned walker still blends the attack");
    check(!stroke.active(adult,1100,16,mixer,0)&&!stroke.active(child,1150,17,mixer,0)&&
          !stroke.active(child,1150,16,mixer,1149)&&!stroke.active(child,1150,16,0xdead,0),
          "adult, knockback, player dodge and unrelated action retain native ownership");
    p::Shape good{{18.f,0.f,138.f},{-4.f,0.f,75.f}};
    p::Shape bent{{45.f,35.f,107.f},{-25.f,58.f,48.f}};
    p::RecoveryPose pose;check(pose.step(900,0,1,true,good,1).capture,"capture young neutral stance");
    check(pose.step(1797,9,16,false,bent,1).weight==1,"113 cm camera regression");
    check(pose.step(2203,9,1,true,bent,1).weight==1,"64 cm hip displacement after native control returns");
    check(pose.step(2300,9,1,true,good,1).weight==1&&pose.step(2320,9,1,true,bent,1).weight==1,
          "one normal sample cannot end the mask prematurely");
    check(pose.step(2500,9,1,true,good,1).weight==1&&pose.step(2600,9,1,true,good,1).weight<1&&
          pose.step(2670,9,1,true,good,1).weight==0,"settled native walking returns smoothly");
    const float origin[3]{0,0,0},f[3]{1,0,0},l[3]{0,1,0},u[3]{0,0,1};
    float eye[3]{18,2,138},root[3]{70,40,8},right[3]{0,1,0},left[3]{-1,0,0};
    p::RelativeEye view;view.remember(eye,origin,f,l,u);eye[2]=137+root[2];
    view.followPlanar(eye,root,right,left,u,1);
    check(eye[0]==68 && eye[1]==58 && eye[2]==145,"stance follows turning root and rising floor without replacing current eye height");
    p::Stroke delayed;
    delayed.takeMode(child,1852078,5);
    check(delayed.active(child,1852796,16,mixer,0)==5 &&
          delayed.active(child,1852860,16,0x7dfa68b9558f5a2dULL,0)==5,
          "a physical mode handoff survives the mixer even if the typed launch was late");
    check(!delayed.active(adult,1852796,16,mixer,0)&&!delayed.active(child,1852796,16,mixer,1852500),
          "neither adult gestures nor an intervening dodge borrow a child handoff");
    p::EyeHistory recent;
    recent.apply(1851900,0,true,1,true,142,142,0);
    recent.apply(1852020,0,true,16,false,120,127,0);
    check(recent.apply(1852078,5,true,16,false,120,123,1)==142,
          "late attack witness never learns the bent mode 16 height");
    for(int i=1;i<=8;i++)check(recent.apply(1852078+i*100,5,true,16,true,122,123,1)==142,
          "late recovery mixer follows the previously delivered child view");
    check(recent.apply(1852900,7,true,16,true,122,122,1)==142,"a chained attack retains the stable child height");
    check(recent.apply(1853000,7,true,1,true,138,138,.5f)==140,"smooth return into the real walking view");
    check(recent.apply(1853050,0,false,6,false,109,109,0)==109&&recent.apply(1853070,8,true,16,false,121,121,1)==121,
          "cinematic entry clears the child reference");
    recent.apply(1853080,0,true,1,true,144,144,0);
    check(recent.apply(1853470,9,true,16,false,118,118,1)==118,"a stalled camera does not borrow an old pose");
    p::Stroke started;
    constexpr u64 heavy=0x9600081c23bec5caULL;
    training_thrust::Tap press;
    press.begin(child,27,1924187,1924337);
    check(!p::startedHeavy(press,child,1924202,27,1),"a press alone cannot retain walking");
    if(press.launch(child,1924203,27,prep))started.witness(child,press.from,27,1,prep);
    check(p::startedHeavy(press,child,1924203,27,1) &&
          !p::startedHeavy(press,child,1924203,26,1) && !p::startedHeavy(press,adult,1924203,27,1) &&
          !p::startedHeavy(press,child,1924337,27,1) && !p::startedHeavy(press,child,1924203,27,2),
          "only the acknowledged child heavy keeps walking before physical contact");
    check(started.active(child,1924203,16,prep,0)==27 &&
          started.active(child,1925031,16,heavy,0)==27 &&
          started.active(child,1926031,16,heavy,0)==27,
          "native heavy starts before the physical stroke at 1924255 and remains visible through recovery");
    check(!started.active(child,1924281,16,heavy,1924265) &&
          !started.active({19,9,true},1924281,16,heavy,0),
          "a new rig or intentional interruption cannot reuse early presentation");
    p::EyeHistory handoff;
    handoff.apply(1924015,0,true,1,true,138,138,0);
    for(u64 t=1924203;t<=1926203;t+=100)
        check(handoff.apply(t,27,true,16,false,105,121,1)==138,"recorded child dip stays out of the headset");
    check(handoff.apply(1926375,27,true,1,true,142,142,.5f)==140 &&
          handoff.apply(1926385,28,true,16,false,121,121,1)==140,
          "single release blend and chained heavy use the delivered height");
    p::RecoveryPose copied;
    copied.step(10,0,1,true,good,1);
    auto low=good;low.head[2]=121;
    check(!copied.step(11,0,1,true,low,1).capture,"low recovery cannot become the walking reference");
    const float pelvis[3]={-6,1,74};
    copied.rememberPelvis(27,pelvis);
    check(copied.copyTarget(27)[0]==-6 && copied.copyTarget(28)[0]==good.hips[0],
          "second palette follows the blended hips only for the matching attack");
}

int main(){
    practicePresentationCases();
    practiceMotionCases();practiceWalkCases();selectionCases();recoveryMovementCases();launchedInstanceCases();
    for(int kind:{0,1,2})for(int state:{1,2,3}){
        reset(kind,0);put(combat,0x500,state);runImpactDriver(combat);
        check(dispatches==1&&calls==1&&markerSerial==5,"matching accepted physical hit reaches native now");
        runImpactDriver(combat);check(dispatches==1&&get<float>(combat,0xefc)==.75f,"one write; next native update uses original time");
        reset(kind,1);runImpactDriver(combat);check(dispatches==1,"native guard break retained");
    }
    for(int kind:{0,1,2}){
        reset(kind,0);put(combat,0xef8,4);runImpactDriver(combat);
        check(dispatches==1&&get<int>(combat,0xef8)==4&&get<float>(combat,0xefc)==.75f,
              "physical touch advances a later native clip and restores its complete marker");
        for(int count:{0,4,7}){
            reset(kind,0);put(clip,0xc60,count);put(combat,0xef8,4);runImpactDriver(combat);
            check(!dispatches&&!markerSerial,"foreign or corrupt future marker left intact");
        }
        reset(kind,0);put(combat,0xef8,4);fp::rigKind=655;runImpactDriver(combat);
        check(!dispatches&&get<int>(combat,0xef8)==4,"adult keeps cross-clip timing");
        reset(kind,9);put(combat,0xef8,4);runImpactDriver(combat);
        check(!dispatches&&!markerSerial,"later clip does not override native guard");
    }
    {
        MarkerScope scope{combat,{4,.75f},{3,.25f},nullptr,true};
        put(combat,0xef8,2);put(combat,0xefc,.25f);scope.restore();
        check(get<int>(combat,0xef8)==2&&get<float>(combat,0xefc)==.25f,
              "original driver authored a different clip at the same phase; preserve both fields");
    }
    for(int code=2;code<=11;++code){reset(0,code);runImpactDriver(combat);check(dispatches==0&&!markerSerial,"other outcomes stay native");}
    for(int n=0;n<13;++n){
        reset(2,0);
        switch(n){
        case 0:fp::rigKind=655;break;case 1:owner.epoch++;break;case 2:inputSerial++;break;
        case 3:typedSerial=0;break;case 4:put(token,0x38,uintptr_t(0x11300));break;
        case 5:put(combat,0x500,4);break;case 6:sample.clip++;break;case 7:contactGate.consumed=true;break;
        case 8:thread++;break;case 9:tick+=1201;break;case 10:contactGate={};break;
        case 11:impactPlan.result=0;break;case 12:put(result,0x28,9);break;
        }
        runImpactDriver(combat);check(dispatches==0&&!markerSerial&&get<float>(combat,0xefc)==.75f,"stale/foreign input never advances");
    }
    reset(0,0);veto=true;runImpactDriver(combat);check(!dispatches&&get<float>(combat,0xefc)==.75f,"native refuses and restores marker");
    veto=false;++tick;runImpactDriver(combat);check(dispatches==1&&markerSerial==5,"next actual native update can accept an earlier refusal");
    for(int kind:{0,1,2}){
        reset(kind,0);put(combat,0x500,1);nativeIntermediate=true;
        runImpactDriver(combat);check(!dispatches&&get<int>(combat,0x500)==3&&!markerSerial,"native phase 1 to 3 has not delivered impact");
        ++tick;nativeTransient=true;runImpactDriver(combat);runImpactDriver(combat);
        check(dispatches==1&&markerSerial==5,"accepted impact once even if the same native driver returns to a preparatory state");
        reset(kind,0);put(combat,0x500,1);nativeIntermediate=true;runImpactDriver(combat);
        put(result,0x28,9);++tick;runImpactDriver(combat);check(!dispatches,"intermediate phase cannot override a revised guard");
        reset(kind,0);fp::rigKind=655;runImpactDriver(combat);
        check(!dispatches&&!markerSerial&&get<float>(combat,0xefc)==.75f,"adult retains original future marker");
        sample.position=.8f;runImpactDriver(combat);
        check(dispatches==1&&!markerSerial&&get<float>(combat,0xefc)==.75f,"original adult transition fires at its authored time");
    }
    reset(0,0,false);runImpactDriver(combat);check(!dispatches,"plan alone never strikes");
    for(int kind:{0,1,2})for(int writer:{0x54b,0x55e,0x595,0x54a})for(int code:{0,1,2,9,10}){
        reset(kind,code);impactPlan={};put(result,0x258,3);u8*returned=nullptr;
        observeReturnedChoice(weapon,token,&returned,true,[&]{
            returned=result;
            if(training_impact::contactDecisionWriter(0x870570+writer,0x870570))
                writingChoice->nativeWrite(result,code);
        });
        runImpactDriver(combat);
        check(dispatches==(writer!=0x54a&&code<=1),"genuine nested result only; all defensive outcomes remain native");
    }
    for(int kind:{0,1,2})for(int test=0;test<14;++test){
        reset(kind,test==2?9:0);impactPlan={};
        u8*returned=nullptr;const bool cached=test!=1;
        const bool expect=test==0||test==1||test==12;
        const int code=test==2?9:0;
        auto*chooser=test==10?otherWeapon:weapon;
        put(chooser,0x5a8,(uintptr_t)combat);put(chooser,0x8a8,(uintptr_t)result);
        put(result,0x258,test==8?2:3);
        if(test==4)put(token,0x38,uintptr_t(0x11500));
        int forwarded=0;
        observeReturnedChoice(chooser,token,&returned,test!=3,[&]{
            ++forwarded;returned=test==5?otherResult:result;
            if(!writingChoice)return;
            if(cached){if(test!=6)writingChoice->cacheTest(false);}
            else writingChoice->nativeWrite(result,code);
            if(test==7)++inputSerial;
        });
        if(test==4)put(token,0x38,uintptr_t(0x11200));
        if(test==9){
            put(token,0x38,uintptr_t(0x11500));
            observeReturnedChoice(chooser,token,&returned,true,[&]{writingChoice->cacheTest(false);});
            put(token,0x38,uintptr_t(0x11200));
        }
        if(test==11){PlanWrite realGuard(combat,(uintptr_t)token,result);wroteOutcome(result,9);}
        if(test==12){ // Another offered result is harmless when this weapon selected our actual one.
            put(otherResult,0x28,1);put(otherResult,0x258,3);returned=otherResult;
            observeReturnedChoice(chooser,token,&returned,true,[&]{writingChoice->nativeWrite(otherResult,1);});
        }
        if(test==13)veto=true;
        runImpactDriver(combat);
        check(forwarded==1&&calls==1&&dispatches==(expect?1:0),"true cache return/new writer, candidate adoption and original defense/refusal");
    }
    for(int kind:{0,1,2})for(int test=0;test<11;++test){
        reset(kind,test==1?0:9);impactPlan={};impactChoices={};
        // As in the retail evaluator, the chosen object is not the separate
        // live result on this weapon. A subsequent real change must agree.
        put(otherResult,0x28,0);put(otherResult,0x258,3);
        put(result,0x28,test==2?9:0);put(result,0x258,test==3?2:3);
        if(test==4)typedSerial=0;
        if(test==5)lifecycle.baseline.target++;
        if(test==6)lifecycle.baseline.interaction++;
        if(test==7)++lifecycle.serial;
        if(test==8)++lifecycle.inputOwner.epoch;
        u8*returned=nullptr;
        if(test!=9)observeReturnedChoice(weapon,token,&returned,true,[&]{
            returned=otherResult;writingChoice->nativeWrite(otherResult,0);
        });
        if(test==10){PlanWrite guarded(combat,(uintptr_t)token,otherResult);wroteOutcome(otherResult,9);}
        runImpactDriver(combat);runImpactDriver(combat);
        check(dispatches==(test==0?1:0),"separate native objects need same target, weapon, agreed result, finalized fresh transition and exact typed action");
    }
    check(training_impact::kindOf(0x0b7cc655658e2e2eULL)<0,"shared combat animation cannot select an attack");
    training_stroke::Pass pass;
    check(training_stroke::attacks(9,-8,0,15,-25,2,false),"forward cut");
    pass.sample(981,981,true,true,true);check(pass.stroke==981,"first physical cut");
    check(!training_stroke::attacks(-8,7,0,-15,25,1,false),"reverse lift");
    pass.sample(1010,1010,true,true,false);check(!pass.stroke,"return cannot own a hit or a lunge");
    check(training_stroke::attacks(2,-1,10,1,0,31,false),"lateral cut");
    check(training_stroke::attacks(12,6,0,15,27,0,false),"deliberately driven rising cut");
    check(!training_stroke::attacks(0,0,0,0,24,1,false),"stationary wrist lifting point");
    check(training_stroke::attacks(8,0,1,12,2,1,true),"charged stab");
    // Actual first recognized sample is already leaving the far side of the
    // target. Preserve both earlier measured blade and body positions so walking
    // through the same coordinates with a still hand can never authorize it.
    for(int mode=0;mode<3;++mode){
        melee::Core core{};melee::Cfg cfg;cfg.minSpeed=1.8f;cfg.minTravelCm=14;cfg.contactCm=0;cfg.sweepMs=1;
        melee::Target target;target.id=1;target.a={0,40,-10};target.b={0,40,10};target.r=7;target.stroke=1000;target.swingAt=1015;
        for(int i=0;i<3;++i){const float x=-52.f+14.f*i;const melee::V3 body={mode==2?x:0,0,0};
            if(mode!=1)core.seed(1000+5*i,{x,0,0},{x,80,0},cfg,&body);}
        const melee::V3 body={mode==2?12.f:0,0,0};melee::Hit actual[2];
        const int hits=core.step(1025,{12,0,0},{12,80,0},&target,1,cfg,actual,2,{},&body);
        check(hits==(mode==0?1:0),"first actual crossing vs erased history and rigidly moving root");
    }
    std::puts("PASS native training contact marker, all kinds and stages, guard/ownership, retraction and directed cuts");
}
