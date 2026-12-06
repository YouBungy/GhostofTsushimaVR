// Included in trainingNative. Native transitions and delivery run on the game
// thread; input identity and the physical Gate remain under its existing lock.
static training_native_pending::Witness pendingWitness;
static u64 pendingAction=0,pendingLaunches=0;
struct PendingState {
    training_thrust::Context owner{};training_native_pending::Native native{};
    u64 serial=0,action=0,launches=0;
};
static auto pendingObserve(training_thrust::Context c) {
    auto native=training_native_pending::observe(c,[](uintptr_t p,void*d,size_t n){return gv_safe_copy(d,(const void*)p,n);});
    uintptr_t vtable=0;
    if(native.valid&&(!gv_safe_copy(&vtable,(const void*)native.weapon,sizeof vtable)||!vtable||fp::classId((u8*)native.weapon)!=24))return training_native_pending::Native{};
    return native;
}
static bool pendingSignature() {
    static int result=0;
    if(!result&&g_base){
        static const u8 sig[]={0x40,0x53,0x48,0x83,0xec,0x20,0x44,0x0f,0xb6,0xc2,0x48,0x8b,0xd9,0x3a,0x91,0x78,0x07,0,0};
        u8 found[sizeof sig];
        result=gv_safe_copy(found,g_base+GV_RVA(0x87c000),sizeof found)&&!memcmp(found,sig,sizeof sig)?1:-1;
    }
    return result==1;
}
static u32 pendingSnapshotFlags(const training_native_pending::Native&n,uintptr_t combat,const training_contact::Gate&g,training_thrust::Context c,u64 serial){
    if(!n.valid)return 1u;
    const bool currentGate=g.at&&g.serial==serial&&training_contact::same(c,g.owner);
    return 3u|(n.combat==combat?4u:0u)|(currentGate&&n.target==g.target?8u:0u)|
        (n.active?16u:0u)|(!n.pending?32u:0u)|(n.target&&n.pending==n.target?64u:0u)|(n.state==4?128u:0u)|(currentGate?256u:0u);
}
static void pendingDiagnostic(training_thrust::Context c,u64 serial,u32 flow,u32 failed){
    AcquireSRWLockExclusive(&lock);lifecycle.observeDelivery(c,serial,flow,failed);ReleaseSRWLockExclusive(&lock);
}
// SetState can publish an approved pending hit before the same strike starts
// its common animation mixer. That one child action is a continuation, while a
// second typed action, a defense, or even a second mixer is a different chain.
// Caller holds the input lock. Native stamp/definition/target and the physical
// contact are independently required again at release and at claim.
static bool samePendingAction(u64 action,u64 count,u64 serial){
    if(lifecycle.launches==count&&lifecycle.lastAction==action)return true;
    return count&&lifecycle.launches>count&&lifecycle.launches-count==1&&
        lifecycle.lastAction==0x0b7cc655658e2e2eULL&&typedSerial==serial&&
        training_impact::kindOf(action)>=0&&training_impact::kindOf(action)==inputKind;
}
static void releasePending() {
    if(fp::rigKind.load()!=634||GetCurrentThreadId()!=t_tick.load())return;
    const auto c=context();const u64 now=GetTickCount64(),serial=vrin::nForced.load();
    if(!pendingSignature()){pendingDiagnostic(c,serial,0,training_native_pending::Signature);return;}
    training_native_pending::Witness ready;training_contact::Gate gate;u64 witnessAction=0,witnessLaunches=0;
    AcquireSRWLockExclusive(&lock);
    ready=pendingWitness;gate=contactGate;witnessAction=pendingAction;witnessLaunches=pendingLaunches;
    const bool input=training_contact::same(c,inputOwner)&&inputSerial==serial&&
        inputKind==gate.kind&&inputDeniedSerial!=serial&&lifecycle.serial==serial&&
        samePendingAction(pendingAction,pendingLaunches,serial);
    lifecycle.observeDelivery(c,serial,training_native_pending::ReleaseSeen,
        (!ready.at?training_native_pending::NoWitness:0u)|(!training_contact::same(c,inputOwner)?training_native_pending::InputOwner:0u)|
        (inputSerial!=serial||lifecycle.serial!=serial?training_native_pending::InputSerial:0u)|
        (inputKind!=gate.kind?training_native_pending::InputKind:0u)|
        (inputDeniedSerial==serial?training_native_pending::InputDenied:0u)|
        (!samePendingAction(pendingAction,pendingLaunches,serial)?training_native_pending::Action:0u));
    ReleaseSRWLockExclusive(&lock);
    if(!input)return;
    const auto native=pendingObserve(c);
    if(!ready.ready(c,now,serial,gate,native)){pendingDiagnostic(c,serial,0,ready.failures(c,now,serial,gate,native));return;}
    // Claim once before calling native code. Hit submission can reenter this
    // namespace; never keep the lock while the engine activates its component.
    AcquireSRWLockExclusive(&lock);
    const bool claim=!pendingWitness.used&&pendingWitness.serial==ready.serial&&
        pendingWitness.at==ready.at&&pendingWitness.native.stamp==ready.native.stamp&&
        contactGate.serial==gate.serial&&contactGate.stroke==gate.stroke&&!contactGate.consumed&&
        training_contact::same(c,inputOwner)&&inputSerial==vrin::nForced.load()&&
        samePendingAction(pendingAction,pendingLaunches,serial);
    if(claim)pendingWitness.used=true;
    lifecycle.observeDelivery(c,serial,training_native_pending::Ready|(claim?training_native_pending::Claimed:0u),claim?0u:training_native_pending::Claim);
    ReleaseSRWLockExclusive(&lock);
    if(!claim||vrin::nForced.load()!=serial){pendingDiagnostic(c,serial,0,claim?training_native_pending::InputSerial:training_native_pending::Claim);return;}
    bool publicationFailed=false;
    ready.deliver(c,now,serial,gate,native,
        [c,serial,&publicationFailed](uintptr_t p,u32 expected,u32 value){u32 current=0;
            const bool stored=!(p&3)&&gv_safe_copy(&current,(const void*)p,sizeof current)&&current==expected&&
                (u32)InterlockedCompareExchange((volatile LONG*)p,(LONG)value,(LONG)expected)==expected;
            publicationFailed=!stored;
            pendingDiagnostic(c,serial,stored?training_native_pending::MaskPublished:0u,stored?0u:training_native_pending::Mask);return stored;},
        [c,serial](uintptr_t weapon){
            AcquireSRWLockExclusive(&lock);
            lifecycle.timing(c,serial,GetTickCount64(),&training_lifecycle::Delivery::activationAt);
            lifecycle.observeDelivery(c,serial,training_native_pending::ActivationCalled,0);
            ReleaseSRWLockExclusive(&lock);
            ((void(*)(u8*,bool))(g_base+GV_RVA(0x87c000)))((u8*)weapon,true);});
    // A refused mask publication never called native activation. Allow a later
    // tick to retry only this unchanged claim; cancellation or any native call
    // remains final. Re-read the native owner/state before releasing the claim.
    if(publicationFailed){
        const auto current=context();const auto live=pendingObserve(current);const u64 retryAt=GetTickCount64();
        AcquireSRWLockExclusive(&lock);
        if(pendingWitness.used&&training_contact::same(pendingWitness.owner,ready.owner)&&
           pendingWitness.serial==ready.serial&&pendingWitness.at==ready.at&&
           pendingWitness.native.stamp==ready.native.stamp&&training_native_pending::sameNative(pendingWitness.native,ready.native)&&
           pendingAction==witnessAction&&pendingLaunches==witnessLaunches&&
           training_contact::same(current,inputOwner)&&inputSerial==serial&&inputDeniedSerial!=serial&&inputKind==gate.kind&&
           lifecycle.serial==serial&&samePendingAction(witnessAction,witnessLaunches,serial)&&
           contactGate.at==gate.at&&contactGate.stroke==gate.stroke&&contactGate.target==gate.target&&contactGate.kind==gate.kind&&
           ready.ready(current,retryAt,vrin::nForced.load(),contactGate,live))pendingWitness.used=false;
        ReleaseSRWLockExclusive(&lock);
    }
}
static PendingState beforeNativeState(u8*combat,int requested) {
    PendingState proof;
    if(requested!=4||fp::rigKind.load()!=634)return proof;
    if(GetCurrentThreadId()!=t_tick.load()){
        // Observation only: workers must not enter context(), which reads the
        // native hero's health. Copy pointer identities without dereferencing
        // that actor, then recheck the published rig/input identity under lock.
        const uintptr_t p=(uintptr_t)combat,base=(uintptr_t)g_base;
        const u64 epoch=fp::rigEpoch.load(),serial=vrin::nForced.load();
        uintptr_t nativeOwner=0,currentHero=0;
        if(p&&p<=UINTPTR_MAX-0x28-(sizeof(uintptr_t)-1)&&base&&
           base<=UINTPTR_MAX-RVA_HERO-(sizeof(uintptr_t)-1)&&
           gv_safe_copy(&nativeOwner,(const void*)(p+0x28),sizeof nativeOwner)&&nativeOwner&&
           gv_safe_copy(&currentHero,(const void*)(base+RVA_HERO),sizeof currentHero)&&currentHero==nativeOwner){
            AcquireSRWLockExclusive(&lock);const auto c=inputOwner;
            if(c.hero==currentHero&&c.epoch==epoch&&fp::rigEpoch.load()==epoch&&fp::rigKind.load()==634&&
               inputSerial==serial&&vrin::nForced.load()==serial)
                lifecycle.observeDelivery(c,serial,0,training_native_pending::OffThread,UINT32_MAX,UINT32_MAX,2);
            ReleaseSRWLockExclusive(&lock);
        }
        return proof;
    }
    const auto c=context();const u64 now=GetTickCount64(),serial=vrin::nForced.load();
    uintptr_t nativeOwner=0;const bool owned=combat&&gv_safe_copy(&nativeOwner,combat+0x28,sizeof nativeOwner)&&nativeOwner==c.hero;
    AcquireSRWLockExclusive(&lock);
    const bool input=training_contact::same(c,inputOwner)&&inputSerial==serial&&serial&&
        now>=inputAt&&now-inputAt<=1800&&lifecycle.serial==serial&&
        lifecycle.firstActionAt&&now>=lifecycle.firstActionAt&&lifecycle.launches;
    if(input){proof.owner=c;proof.serial=serial;proof.action=lifecycle.lastAction;proof.launches=lifecycle.launches;}
    if(owned)lifecycle.observeDelivery(c,serial,input?training_native_pending::InputEligible:0u,
        (!training_contact::same(c,inputOwner)?training_native_pending::InputOwner:0u)|
        (inputSerial!=serial||lifecycle.serial!=serial?training_native_pending::InputSerial:0u)|
        (now<inputAt||now-inputAt>1800?training_native_pending::InputAge:0u)|
        (!lifecycle.firstActionAt||now<lifecycle.firstActionAt||!lifecycle.launches?training_native_pending::Action:0u),UINT32_MAX,UINT32_MAX,1);
    ReleaseSRWLockExclusive(&lock);
    if(!input)return {};
    proof.native=pendingObserve(c);
    if(owned){AcquireSRWLockExclusive(&lock);lifecycle.observeDelivery(c,serial,0,proof.native.valid?0u:training_native_pending::Snapshot,pendingSnapshotFlags(proof.native,(uintptr_t)combat,contactGate,c,serial));ReleaseSRWLockExclusive(&lock);}
    if(!proof.native.valid||proof.native.combat!=(uintptr_t)combat)return {};
    return proof;
}
static void afterNativeState(const PendingState&before,u8*combat,int requested) {
    if(!before.serial||GetCurrentThreadId()!=t_tick.load())return;
    const auto c=context();const auto after=pendingObserve(c);const u64 serial=vrin::nForced.load();
    const bool diagnosticSame=training_contact::same(c,before.owner)&&serial==before.serial;
    if(after.combat!=(uintptr_t)combat){if(diagnosticSame){AcquireSRWLockExclusive(&lock);lifecycle.observeDelivery(c,serial,0,training_native_pending::Snapshot,UINT32_MAX,pendingSnapshotFlags(after,(uintptr_t)combat,contactGate,c,serial));ReleaseSRWLockExclusive(&lock);}return;}
    AcquireSRWLockExclusive(&lock);
    const bool input=training_contact::same(c,inputOwner)&&inputSerial==serial&&
        lifecycle.serial==serial&&samePendingAction(before.action,before.launches,serial);
    if(input&&diagnosticSame&&after.state==4)lifecycle.timing(c,serial,GetTickCount64(),&training_lifecycle::Delivery::impactAt);
    const bool accepted=input&&pendingWitness.note(before.owner,c,before.serial,serial,GetTickCount64(),requested,before.native,after);
    if(diagnosticSame)lifecycle.observeDelivery(c,serial,(input?training_native_pending::AfterEligible:0u)|(accepted?training_native_pending::WitnessAccepted:0u),
        accepted?0u:training_native_pending::WitnessDeclined,UINT32_MAX,pendingSnapshotFlags(after,(uintptr_t)combat,contactGate,c,serial));
    if(accepted){
        pendingAction=before.action;pendingLaunches=before.launches;
    }
    ReleaseSRWLockExclusive(&lock);
}
