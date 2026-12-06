// Included inside trainingNative. The native player planner issues an actual
// decision for the token in argument six. A guard, a dodge, a stale result
// object or even another attack by this same actor cannot authorize a hit.
static training_impact::Plan impactPlan;
static training_impact::Choices impactChoices;
static u64 typedSerial=0,markerSerial=0;

// Native SetState(0) selects the partner, weapon, attack definition and result.
// The original attack driver consumes that same result in state 4, including
// for blocked or reversed strikes. Bind its own selection to the physical
// request before its normal impact clock runs; never set a combat outcome.
struct SelectedImpact {
    training_thrust::Context owner{};
    u64 serial=0,stroke=0;int kind=-1;
    uintptr_t combat=0,token=0,target=0,weapon=0,params=0,definition=0,result=0;u64 generation=0;
};
static SelectedImpact selectedImpact;
static u64 impactGeneration=0;
// Capture the native animation *instance*. A lesson can start the attack
// before SetState copies the author's result, or replace a result object
// while keeping that exact live attack. An id or cached outcome alone is
// insufficient to retime it or suppress the follow-through.
struct LaunchedClock {
    training_thrust::Context owner{};u64 serial=0,stroke=0;int kind=-1;
    uintptr_t typed=0,continuation=0;u64 typedId=0;
    // Recovery can use several consecutive instances of the shared mixer.
    // The impact driver's stricter one-mixer rule remains in currentClockChain.
    uintptr_t previousMixer=0,latestMixer=0;u64 mixerLaunch=0;
    uintptr_t preparation=0;
};
static LaunchedClock launchedClock;
static training_presentation::Stroke practiceView;
static void rememberClock(training_thrust::Context c,u64 serial,uintptr_t action,u64 id){
    if(!c.training||inputKind<0||inputKind>2||!action||!inputStroke||!serial||serial!=inputSerial||inputDeniedSerial==serial||
       !training_contact::same(c,inputOwner))return;
    if(launchedClock.serial==serial&&launchedClock.kind<0)return;
    practiceView.witness(c,lifecycle.inputAt,serial,inputKind,id);
    if(inputKind>0&&!lifecycle.typedLaunch&&lifecycle.lastAction==id&&
       (id==training_thrust::Tap::startAction||id==training_thrust::Tap::secondStartAction)&&
       (lifecycle.launches==1||(lifecycle.launches==2&&launchedClock.serial==serial&&launchedClock.preparation))){
        launchedClock={c,serial,inputStroke,inputKind,0,0,0};
        launchedClock.preparation=action;
        return;
    }
    if(training_impact::kindOf(id)==inputKind){
        if(launchedClock.serial==serial&&launchedClock.typed&&launchedClock.typed!=action){
            launchedClock.continuation=0;launchedClock.kind=-1;return;
        }
        launchedClock={c,serial,inputStroke,inputKind,action,0,id};
    }else if(id==0x0b7cc655658e2e2eULL&&launchedClock.serial==serial&&launchedClock.kind==inputKind&&
             !lifecycle.ambiguousTyped&&lifecycle.typedLaunch){
        const bool first=lifecycle.launches==lifecycle.typedLaunch+1;
        if(first)launchedClock.continuation=action;
        if(first||(launchedClock.mixerLaunch&&lifecycle.launches==launchedClock.mixerLaunch+1)){
            launchedClock.previousMixer=launchedClock.latestMixer;
            launchedClock.latestMixer=action;
            launchedClock.mixerLaunch=lifecycle.launches;
        }
    }
}
// A new guard, turn or reaction can start while the engine still retains its
// previous animation pointer. Only the launch sequence of this stroke counts.
// Caller holds the training lock.
static bool currentClockChain(const LaunchedClock& clock,u64 serial){
    constexpr u64 mixer=0x0b7cc655658e2e2eULL;
    return clock.typed&&clock.serial==serial&&clock.kind==inputKind&&serial!=inputDeniedSerial&&
        lifecycle.serial==serial&&!lifecycle.ambiguousTyped&&lifecycle.typedLaunch&&
        lifecycle.typedAction==clock.typedId&&
        ((lifecycle.launches==lifecycle.typedLaunch&&lifecycle.lastAction==clock.typedId)||
         (clock.continuation&&lifecycle.launches==lifecycle.typedLaunch+1&&lifecycle.lastAction==mixer));
}
// Movement belongs to the player from the witnessed heavy preparation through
// the last contiguous recovery mixer. A miss still plays the full animation.
static bool ownsPracticeMotion(training_thrust::Context c,u64 now,uintptr_t instance,u64 id,bool stopped) {
    if(!c.training||!instance||!id||stopped)return false;
    AcquireSRWLockShared(&lock);
    const auto& clock=launchedClock;
    const bool owner=(inputKind==1||inputKind==2)&&inputSerial&&inputSerial==vrin::nForced.load()&&
        inputSerial!=inputDeniedSerial&&inputSerial==clock.serial&&clock.kind==inputKind&&
        inputStroke&&clock.stroke==inputStroke&&training_contact::same(c,inputOwner)&&training_contact::same(c,clock.owner)&&
        lifecycle.serial==inputSerial&&!lifecycle.ambiguousTyped&&lifecycle.lastAction==id&&
        now>=lifecycle.inputAt&&now-lifecycle.inputAt<=training_thrust::lifeMs;
    const bool prep=!lifecycle.typedLaunch&&clock.preparation==instance&&
        (id==training_thrust::Tap::startAction||id==training_thrust::Tap::secondStartAction);
    const bool strike=currentClockChain(clock,inputSerial)&&clock.typed==instance&&id==clock.typedId;
    const bool mix=id==0x0b7cc655658e2e2eULL&&clock.latestMixer==instance&&clock.mixerLaunch&&
        clock.mixerLaunch==lifecycle.launches&&clock.typedId==lifecycle.typedAction;
    ReleaseSRWLockShared(&lock);
    return owner&&(prep||strike||mix);
}
static bool ownLiveClock(const LaunchedClock& source,const training_contact::Gate& touch,
        training_thrust::Context c,const u8* combat,
        const u8* clip,u64 now){
    if(!source.typed||source.serial!=touch.serial||source.stroke!=touch.stroke||source.kind!=touch.kind||
       !training_contact::same(source.owner,c)||!training_contact::same(touch.owner,c)||
       !touch.at||now<touch.at||now-touch.at>1200||!touch.target||
       !combat||!clip)return false;
    const uintptr_t instance=reinterpret_cast<uintptr_t>(clip);
    const bool main=source.typed==instance;
    if(!main&&source.continuation!=instance)return false;
    uintptr_t actor=0,definition=0,selected=0;u64 id=0;
    return gv_safe_copy(&actor,combat+0x28,8)&&actor==c.hero&&
           gv_safe_copy(&actor,clip+0x38,8)&&actor==c.hero&&
           gv_safe_copy(&definition,clip+0x28,8)&&definition&&
           gv_safe_copy(&selected,combat+0x580,8)&&definition==selected&&
           gv_safe_copy(&id,reinterpret_cast<const void*>(definition+0x18),8)&&
           id==(main?source.typedId:0x0b7cc655658e2e2eULL);
}
// Keep the authored opening of the current physical strike. A guard reaction,
// a preparation or a delayed recovery mixer cannot originate another step.
static float openingStep(u8* hero,float dx,float dy,uint32_t tick,float unitsPerMetre){
    if(!(dx>0.f))return 0;
    const auto c=context();
    if(!c.training || c.hero!=(uintptr_t)hero)return 0;
    const auto now=GetTickCount64();
    AcquireSRWLockExclusive(&lock);
    const auto& source=launchedClock;
    const bool touched=contactGate.serial==inputSerial && contactGate.stroke==inputStroke && contactGate.at;
    const bool own=inputSerial && inputSerial==vrin::nForced.load() && inputSerial!=inputDeniedSerial &&
        inputStroke && source.stroke==inputStroke && training_contact::same(c,source.owner) &&
        training_contact::same(c,inputOwner) && lifecycle.serial==inputSerial &&
        currentClockChain(source,inputSerial) && lifecycle.launches==lifecycle.typedLaunch;
    static training_impact::Approach approach;
    const float scale=own && !touched ? approach.scale(c,inputStroke,inputSerial,lifecycle.inputAt,
        now,tick,dx,dy,unitsPerMetre) : 0.f;
    ReleaseSRWLockExclusive(&lock);
    return scale;
}
static bool deliveredAttackMotion(u8*hero){
    if(!hero||fp::rigKind.load()!=634)return false;
    const auto c=context();const auto now=GetTickCount64();
    if(!c.training||c.hero!=(uintptr_t)hero)return false;
    AcquireSRWLockShared(&lock);
    const auto gate=contactGate;auto source=launchedClock;
    const bool mixers=source.mixerLaunch&&source.mixerLaunch==lifecycle.launches&&
        source.serial==lifecycle.serial&&lifecycle.lastAction==0x0b7cc655658e2e2eULL&&
        !lifecycle.ambiguousTyped&&source.kind==inputKind&&source.typedId==lifecycle.typedAction;
    const bool delivered=gate.consumed&&gate.serial&&gate.serial==typedSerial&&gate.serial==inputSerial&&
        gate.serial!=inputDeniedSerial&&gate.serial==vrin::nForced.load()&&(currentClockChain(source,gate.serial)||mixers);
    ReleaseSRWLockShared(&lock);
    if(!delivered)return false;
    u8* combat=nullptr;u8* clip=nullptr;
    if(!gv_safe_copy(&combat,hero+0x9c8,8)||!combat||!gv_safe_copy(&clip,combat+0xea0,8)||!clip)return false;
    if(mixers){
        const auto instance=reinterpret_cast<uintptr_t>(clip);
        source.continuation=(instance==source.latestMixer||instance==source.previousMixer)?instance:0;
    }
    return ownLiveClock(source,gate,c,combat,clip,now);
}
static SelectedImpact beforeImpactSelection(u8*combat,int requested,u8*params) {
    SelectedImpact s;
    if(!combat||fp::rigKind.load()!=634||GetCurrentThreadId()!=t_tick.load()||
       (requested!=0&&requested!=-1&&requested!=5))return s;
    int old=-2;uintptr_t mine=0,actor=0;const auto c=context();
    if(!c.training||!gv_safe_copy(&mine,(void*)(c.hero+0x9c8),8)||mine!=(uintptr_t)combat||
       !gv_safe_copy(&actor,combat+0x28,8)||actor!=c.hero||
       !gv_safe_copy(&old,combat+0x500,4)||old==requested)return s;
    AcquireSRWLockExclusive(&lock);
    selectedImpact={};++impactGeneration;
    const u64 seq=vrin::nForced.load();
    if(requested==0&&params&&seq&&seq==inputSerial&&inputDeniedSerial!=seq&&inputStroke&&
       training_contact::same(c,inputOwner)&&inputKind>=0&&inputKind<=2)
        {s={c,seq,inputStroke,inputKind,(uintptr_t)combat};s.generation=impactGeneration;}
    ReleaseSRWLockExclusive(&lock);
    int type=-1;
    if(!s.serial||!gv_safe_copy(&s.token,params,8)||!s.token||
       !gv_safe_copy(&type,(void*)(s.token+0x30),4)||(type!=0&&type!=1&&type!=7)||
       !gv_safe_copy(&s.target,(void*)(s.token+0x38),8)||!s.target||s.target==c.hero||
       !gv_safe_copy(&s.weapon,params+8,8)||!s.weapon||
       !gv_safe_copy(&s.params,params+0x10,8)||!s.params||
       !gv_safe_copy(&s.definition,params+0x20,8)||!s.definition||
       !gv_safe_copy(&s.result,params+0x980,8)||!s.result)return {};
    return s;
}
static bool selectedFields(const SelectedImpact&s){
    uintptr_t token=0,target=0,weapon=0,params=0,definition=0,result=0;
    return s.serial&&gv_safe_copy(&weapon,(void*)(s.combat+0x570),8)&&weapon==s.weapon&&
        gv_safe_copy(&result,(void*)(weapon+0x678),8)&&result==s.result&&
        gv_safe_copy(&target,(void*)(s.token+0x38),8)&&target==s.target&&
        gv_safe_copy(&token,(void*)(s.combat+0x510),8)&&token==s.token&&
        gv_safe_copy(&params,(void*)(s.combat+0x578),8)&&params==s.params&&
        gv_safe_copy(&definition,(void*)(s.combat+0x580),8)&&definition==s.definition;
}
static void afterImpactSelection(const SelectedImpact&s,u8*combat){
    if(!s.serial)return;
    int state=-1;const auto c=context();
    if(s.combat!=(uintptr_t)combat||!training_contact::same(s.owner,c)||
       !gv_safe_copy(&state,combat+0x500,4)||state<0||state>3||
       !selectedFields(s))return;
    AcquireSRWLockExclusive(&lock);
    if(s.generation==impactGeneration&&s.serial==vrin::nForced.load()&&s.serial==inputSerial&&inputDeniedSerial!=s.serial&&
       s.stroke==inputStroke&&s.kind==inputKind&&training_contact::same(c,inputOwner))selectedImpact=s;
    ReleaseSRWLockExclusive(&lock);
}
// The constructor stores this action's exact definition & actor at +28/+38.
// The game only publishes a class-318/319 action to combat+EA0 when its
// definition matches combat+580. A shared mixer may immediately follow a
// typed attack; it cannot authenticate a stroke on its own.
static bool selectedChain(const SelectedImpact&s,const training_contact::Gate&g){
    if(!s.serial||s.serial!=inputSerial||s.serial!=typedSerial||s.serial!=g.serial||
       s.serial==inputDeniedSerial||s.serial!=lifecycle.serial||s.stroke!=inputStroke||
       s.stroke!=g.stroke||s.kind!=inputKind||s.kind!=g.kind||s.target!=g.target||
       !training_contact::same(s.owner,inputOwner)||!training_contact::same(s.owner,g.owner)||
       lifecycle.ambiguousTyped||!lifecycle.typedLaunch||training_impact::kindOf(lifecycle.typedAction)!=s.kind)return false;
    return (lifecycle.launches==lifecycle.typedLaunch&&lifecycle.lastAction==lifecycle.typedAction)||
        (lifecycle.launches==lifecycle.typedLaunch+1&&lifecycle.lastAction==0x0b7cc655658e2e2eULL);
}
static bool selectedClock(const SelectedImpact&s,training_thrust::Context c,const training_contact::Gate&g,
                          const training_lifecycle::Plan&live,uintptr_t combat,u8*clip,u64 typedId,u64 lastId,u64 now){
    uintptr_t actor=0,definition=0;u64 action=0;
    constexpr u64 mixer=0x0b7cc655658e2e2eULL;
    return s.combat==combat&&training_contact::same(s.owner,c)&&g.at&&now>=g.at&&now-g.at<=1200&&
        !g.consumed&&live.valid&&live.interaction==s.weapon&&live.target==s.target&&live.result==s.result&&
        selectedFields(s)&&gv_safe_copy(&definition,clip+0x28,8)&&definition==s.definition&&
        gv_safe_copy(&action,(void*)(definition+0x18),8)&&(action==typedId||(action==mixer&&lastId==mixer))&&
        gv_safe_copy(&actor,clip+0x38,8)&&actor==c.hero;
}
static thread_local training_impact::Plan *writingPlan=nullptr;
struct PlanWrite {
    training_impact::Plan value{},*previous=writingPlan;
    PlanWrite(u8*combat,uintptr_t token,u8*result){
        writingPlan=nullptr;
        if(!combat||!token||!result||GetCurrentThreadId()!=t_tick.load())return;
        const auto c=context();uintptr_t owner=0,target=0,weapon=0;int type=-1;
        if(!c.training||!gv_safe_copy(&owner,combat+0x28,sizeof owner)||owner!=c.hero||
           !gv_safe_copy(&weapon,combat+0x570,sizeof weapon)||!weapon||
           !gv_safe_copy(&type,(void*)(token+0x30),sizeof type)||(type!=0&&type!=1&&type!=7)||
           !gv_safe_copy(&target,(void*)(token+0x38),sizeof target)||!target||target==c.hero)return;
        const auto serial=vrin::nForced.load();
        AcquireSRWLockShared(&lock);
        if(serial&&serial==inputSerial&&training_contact::same(c,inputOwner))
            value={c,serial,(uintptr_t)combat,target,(uintptr_t)result,-1,weapon};
        ReleaseSRWLockShared(&lock);
        if(value.serial)writingPlan=&value;
    }
    ~PlanWrite(){writingPlan=previous;}
};
static void wroteOutcome(u8*result,int code){
    auto*p=writingPlan;
    if(!p||p->result!=(uintptr_t)result)return;
    AcquireSRWLockExclusive(&lock);
    if(p->serial==inputSerial&&p->serial==vrin::nForced.load()&&training_contact::same(p->owner,inputOwner)){
        impactPlan=*p;impactPlan.code=code;
    }
    ReleaseSRWLockExclusive(&lock);
}
struct ChoiceWrite;
static thread_local ChoiceWrite* writingChoice=nullptr;
struct ChoiceWrite {
    ChoiceWrite* previous=writingChoice;
    training_impact::Plan plan{};u8*weapon=nullptr;
    uintptr_t cached=0,written=0;int code=-1;bool usedCache=false;
    ChoiceWrite(u8*comp,u8*token,bool playerCaller){
        writingChoice=nullptr;
        if(!playerCaller||!comp||!token||GetCurrentThreadId()!=t_tick.load())return;
        const auto c=context();uintptr_t ownerCombat=0,linked=0,actor=0,who=0;int type=-1;
        if(!c.training||!gv_safe_copy(&linked,comp+0x5a8,8)||!linked||
           !gv_safe_copy(&ownerCombat,(const void*)(c.hero+0x9c8),8)||ownerCombat!=linked||
           !gv_safe_copy(&actor,(const void*)(linked+0x28),8)||actor!=c.hero||
           !gv_safe_copy(&type,token+0x30,4)||(type!=0&&type!=1&&type!=7)||
           !gv_safe_copy(&who,token+0x38,8)||!who||who==c.hero)return;
        const auto seq=vrin::nForced.load();
        AcquireSRWLockShared(&lock);
        if(seq&&seq==inputSerial&&training_contact::same(c,inputOwner))plan={c,seq,linked,who,0,-1,(uintptr_t)comp};
        ReleaseSRWLockShared(&lock);
        if(plan.serial){weapon=comp;writingChoice=this;}
    }
    ~ChoiceWrite(){writingChoice=previous;}
    void cacheTest(bool result){
        if(!result&&weapon){usedCache=gv_safe_copy(&cached,weapon+0x8a8,8)&&cached;}
    }
    void nativeWrite(u8*dst,int value){
        if(dst&&value>=0&&value<=11){written=(uintptr_t)dst;code=value;}
    }
    void finish(u8**out){
        if(!plan.serial||!out)return;
        uintptr_t result=0;int value=-1,state=-1;
        if(!gv_safe_copy(&result,out,8)||!result||!gv_safe_copy(&value,(const void*)(result+0x28),4)||
           !gv_safe_copy(&state,(const void*)(result+0x258),4)||state!=3||value<0||value>11)return;
        const bool fresh=written==result&&code==value;
        if(!fresh&&(!usedCache||cached!=result))return;
        plan.result=result;plan.code=value;
        AcquireSRWLockExclusive(&lock);
        if(plan.serial==inputSerial&&plan.serial==vrin::nForced.load()&&training_contact::same(plan.owner,inputOwner))
            impactChoices.put(plan);
        ReleaseSRWLockExclusive(&lock);
    }
};
template<class Select>
static void observeReturnedChoice(u8*weapon,u8*token,u8**out,bool playerCaller,Select select){
    ChoiceWrite proof(weapon,token,playerCaller);
    select();
    proof.finish(out);
}
using ImpactDriver=void(*)(u8*);
using ReadClip=training_impact::Time*(*)(u8*,training_impact::Time*);
static ImpactDriver originalImpactDriver=nullptr;
static ReadClip readImpactClip=nullptr;
// The paired phase converts the real animation id into the combat owner's
// timeline. Later phases compare the action's own clip index directly.
static bool contactClock(u8*combat,u8*action,int phase,training_impact::Time local,
                         training_impact::Time& value,int& count){
    value=local;uintptr_t partner=0;
    if(phase!=1)return true;
    if(!gv_safe_copy(&partner,combat+0xa10,sizeof partner))return false;
    if(!partner)return true;
    int actionCount=0,rootCount=0,id=-1;
    if(!gv_safe_copy(&actionCount,action+0xc60,4)||actionCount<1||actionCount>6||
       local.clip<0||local.clip>=actionCount||
       !gv_safe_copy(&id,action+0x840+local.clip*0xb0,4)||id<0||
       !gv_safe_copy(&rootCount,combat+0x9b0,4)||rootCount<1||rootCount>6)return false;
    for(int i=0;i<rootCount;++i){
        int authored=-1;
        if(!gv_safe_copy(&authored,combat+0x590+i*0xb0,4))return false;
        if(authored==id){value.clip=i;count=rootCount;return true;}
    }
    return false;
}
struct MarkerScope {
    u8*combat=nullptr;training_impact::Time marker{},temporary{};MarkerScope*previous=nullptr;
    bool installed=false,reachedImpact=false;
    training_contact::Gate touch{};training_lifecycle::Plan plan{};u8*clip=nullptr;
    u64 generation=0;bool nested=false;
    training_impact::Time actionTime{};
    void restore(){
        if(!installed)return;
        installed=false;
        training_impact::Time observed;
        if(gv_safe_copy(&observed,combat+0xef8,sizeof observed)&&training_impact::sameTime(observed,temporary))
            memcpy(combat+0xef8,&marker,sizeof marker);
    }
};
static thread_local MarkerScope* liveMarker=nullptr;
static void restoreMarker(u8*combat){
    if(liveMarker&&liveMarker->combat==combat)liveMarker->restore();
}
static void observeMarkerTransition(u8*combat,int requested){
    auto*scope=liveMarker;
    if(!scope||scope->combat!=combat||scope->nested)return;
    int actual=-1;
    if(!gv_safe_copy(&actual,combat+0x500,sizeof actual)||actual!=requested)return;
    if(actual==4){scope->reachedImpact=true;return;}
    if((actual!=2&&actual!=3)||scope->reachedImpact)return;
    // The retail driver loops on a state change inside the SAME invocation.
    // SetState scripts get the original marker; give the driver's next
    // comparison the contact time only if the scripts kept the same attack.
    const auto&g=scope->touch;const auto c=context();const auto live=lifecyclePlan(c);
    u8*currentClip=nullptr;int finalized=-1;training_impact::Time authored{};
    if(!training_contact::same(g.owner,c)||!live.valid||live.target!=g.target||
       live.interaction!=scope->plan.interaction||live.result!=scope->plan.result||live.code!=scope->plan.code||
       !gv_safe_copy(&currentClip,combat+0xea0,sizeof currentClip)||currentClip!=scope->clip||
       !gv_safe_copy(&finalized,(void*)(live.result+0x258),sizeof finalized)||finalized!=3||
       !gv_safe_copy(&authored,combat+0xef8,sizeof authored)||!training_impact::sameTime(authored,scope->marker))return;
    AcquireSRWLockShared(&lock);
    const bool same=g.serial==inputSerial&&g.serial==typedSerial&&g.serial==vrin::nForced.load()&&
        g.serial!=inputDeniedSerial&&g.serial==contactGate.serial&&!contactGate.consumed&&
        g.stroke==contactGate.stroke&&g.target==contactGate.target&&scope->generation==impactGeneration&&
        training_contact::same(g.owner,contactGate.owner);
    ReleaseSRWLockShared(&lock);
    if(same){
        scope->temporary=scope->actionTime;
        memcpy(combat+0xef8,&scope->temporary,sizeof scope->temporary);scope->installed=true;
    }
}
static void runImpactDriver(u8*combat){
    if(liveMarker&&liveMarker->combat==combat){
        liveMarker->restore();
        liveMarker->nested=true;
        originalImpactDriver(combat);return;
    }
    if(!combat||fp::rigKind.load()!=634||GetCurrentThreadId()!=t_tick.load()||!readImpactClip){
        originalImpactDriver(combat);return;
    }
    // Snapshot scalars under the input lock and release it before entering
    // engine code. SetState, the native receiver and action launch can reenter.
    training_impact::Plan direct;training_impact::Choices choices;training_contact::Gate g;u64 serial=vrin::nForced.load(),typed=0;
    AcquireSRWLockShared(&lock);
    SelectedImpact selection{};const u64 typedId=lifecycle.typedAction,lastId=lifecycle.lastAction;
    if(selectedImpact.combat==(uintptr_t)combat&&selectedChain(selectedImpact,contactGate))selection=selectedImpact;
    const auto launched=launchedClock;
    const bool witnessed=currentClockChain(launched,serial);
    const bool active=serial&&serial==inputSerial&&serial==contactGate.serial&&
        !contactGate.consumed&&markerSerial!=serial&&
        (witnessed||selection.serial||impactPlan.combat==(uintptr_t)combat||impactChoices.has(serial,(uintptr_t)combat));
    training_lifecycle::Plan before;
    if(active){direct=impactPlan;choices=impactChoices;g=contactGate;typed=typedSerial;
        if(lifecycle.serial==serial&&training_contact::same(lifecycle.inputOwner,g.owner))before=lifecycle.baseline;
    }
    ReleaseSRWLockShared(&lock);
    if(!active){originalImpactDriver(combat);return;}
    const auto c=context();const auto live=lifecyclePlan(c);int state=-1;
    int resultState=-1;
    const bool finalized=live.valid&&gv_safe_copy(&resultState,(const void*)(live.result+0x258),sizeof resultState)&&resultState==3;
    const auto p=choices.selected(direct,serial,(uintptr_t)combat,before,live,finalized);
    u8*clip=nullptr;training_impact::Time marker,current;int clipCount=0;
    const bool planned=live.valid&&p.weapon==live.interaction&&
        training_impact::authorizes(p,g,c,serial,typed,GetTickCount64(),(uintptr_t)combat,live.target,live.result,live.code);
    if(!gv_safe_copy(&state,combat+0x500,sizeof state)||state<1||state>3||
       !gv_safe_copy(&clip,combat+0xea0,sizeof clip)||!clip){originalImpactDriver(combat);return;}
    // The native setter can still replace the outcome in phases 0, 1 and 2.
    // Wait for the actual selected object's finalized state before retiming.
    const bool currentInstance=witnessed&&finalized&&live.target==g.target&&
        ownLiveClock(launched,g,c,combat,clip,GetTickCount64());
    const bool ownsClock=selection.serial&&finalized&&selectedClock(selection,c,g,live,(uintptr_t)combat,clip,typedId,lastId,GetTickCount64());
    training_impact::Time due;
    if((!planned&&!ownsClock&&!currentInstance)||
       !gv_safe_copy(&marker,combat+0xef8,sizeof marker)||readImpactClip(clip,&current)!=&current||
       (marker.clip>current.clip&&!gv_safe_copy(&clipCount,clip+0xc60,sizeof clipCount))||
       !contactClock(combat,clip,state,current,due,clipCount)||
       !training_impact::dueAtContact(state,due,marker,clipCount)){
        originalImpactDriver(combat);return;
    }
    AcquireSRWLockExclusive(&lock);
    const auto stillChosen=impactChoices.selected(impactPlan,serial,(uintptr_t)combat,before,live,finalized);
    const bool currentStroke=serial==vrin::nForced.load()&&serial==typedSerial&&serial==inputSerial&&
        ((currentInstance&&launchedClock.serial==serial&&launchedClock.typed==launched.typed&&
          launchedClock.kind==g.kind&&currentClockChain(launchedClock,serial)&&
          ((uintptr_t)clip==launched.typed||launchedClock.continuation==(uintptr_t)clip))||
         (planned&&serial==stillChosen.serial&&stillChosen.code==p.code)||
         (ownsClock&&selectedImpact.generation==selection.generation&&selectedImpact.combat==selection.combat&&selectedImpact.token==selection.token&&
          selectedImpact.params==selection.params&&selectedImpact.definition==selection.definition&&
          selectedImpact.result==selection.result&&selectedChain(selectedImpact,contactGate)))&&
        contactGate.stroke==g.stroke&&contactGate.target==g.target&&!contactGate.consumed&&markerSerial!=serial;
    if(currentStroke){
        markerSerial=serial;lifecycle.timing(c,serial,GetTickCount64(),&training_lifecycle::Delivery::markerAt);
    }
    ReleaseSRWLockExclusive(&lock);
    if(!currentStroke){originalImpactDriver(combat);return;}
    MarkerScope scope{combat,marker,due,liveMarker,true};
    scope.touch=g;scope.plan=live;scope.clip=clip;scope.generation=impactGeneration;scope.actionTime=current;
    liveMarker=&scope;
    memcpy(combat+0xef8,&scope.temporary,sizeof scope.temporary);
    originalImpactDriver(combat);
    // A busy script may decline every transition. Restore in both paths.
    // When the game does transition, hIState restores BEFORE its script runs.
    scope.restore();liveMarker=scope.previous;
    // Phase 1 can first enter 2/3. Their native impact comparison is distinct.
    // A refused attempt or an intermediate transition must not spend the next
    // genuine update, but entering native impact (even transiently) is final.
    int after=-1;
    if(scope.reachedImpact||scope.nested||!gv_safe_copy(&after,combat+0x500,sizeof after)||after<1||after>3)return;
    AcquireSRWLockExclusive(&lock);
    if(markerSerial==serial&&inputSerial==serial&&vrin::nForced.load()==serial&&
       training_contact::same(c,inputOwner)&&contactGate.serial==serial&&
       contactGate.stroke==g.stroke&&contactGate.target==g.target&&!contactGate.consumed)
        markerSerial=0;
    ReleaseSRWLockExclusive(&lock);
}
