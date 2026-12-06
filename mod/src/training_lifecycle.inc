// Included inside trainingNative; state is protected by its existing lock.
static training_lifecycle::Trace lifecycle;
static training_lifecycle::Plan lifecyclePlan(training_thrust::Context c) {
    return training_lifecycle::readPlan(c,[](uintptr_t p,void*d,size_t n){return gv_safe_copy(d,(const void*)p,n);});
}
static void sampleLifecycle(u64 now) {
    static u64 sampled=0;if(now>=sampled&&now-sampled<50)return;sampled=now;
    if(!TryAcquireSRWLockExclusive(&lock))return;
    if(lifecycle.pending.at){const auto c=context();
        lifecycle.sample(c,now,vrin::nForced.load(),lifecyclePlan(c));}
    ReleaseSRWLockExclusive(&lock);
}
static void drainLifecycle(u64) {
    static unsigned printed=0;if(printed>=256)return;
    training_lifecycle::Record batch[4]{};unsigned n=0;u64 lost=0;
    if(!TryAcquireSRWLockExclusive(&lock))return;
    while(n<4&&printed+n<256&&lifecycle.pop(batch[n]))++n;
    lost=lifecycle.dropped;ReleaseSRWLockExclusive(&lock);
    for(unsigned i=0;i<n;++i){const auto&r=batch[i];++printed;
        const char*ends[]={"unknown","native receiver","expired without receiver","replaced by next input/contact","scene boundary","context lost","input serial changed"};
        const char*plans[]={"damage","break","kill","stun","no reaction","deflected","bound","miss","perfect miss","blocked","reversed","perfect reversed"};
        auto fromTouch=[&](u64 when){return when?static_cast<long long>(when)-static_cast<long long>(r.at):-9999LL;};
        logf("TRAINING LIFECYCLE: stroke %llu input %llu kind %d -> %s after %llu ms; native launches %llu first +%llu ms last %016llx; fresh matching-target plan %d (%s); native refusals %llu reasons 0x%x proof %u; native-delivery calls %08x before %03x after %03x flow %03x failed %08x; receipt overflow %llu; ms from physical touch: typed %lld marker %lld native-impact %lld activation %lld (-9999 unseen)",
            (unsigned long long)r.stroke,(unsigned long long)r.serial,r.kind,
            r.end>=1&&r.end<=6?ends[r.end]:ends[0],(unsigned long long)(r.endAt>=r.at?r.endAt-r.at:0),
            (unsigned long long)r.launches,(unsigned long long)(r.firstActionAt>=r.inputAt?r.firstActionAt-r.inputAt:0),
            (unsigned long long)r.lastAction,r.plan,r.plan>=0&&r.plan<=11?plans[r.plan]:"unknown",
            (unsigned long long)r.refusals,r.reason,r.proof,r.delivery.calls,r.delivery.before,r.delivery.after,
            r.delivery.flow,r.delivery.failures,(unsigned long long)lost,fromTouch(r.delivery.typedAt),
            fromTouch(r.delivery.markerAt),fromTouch(r.delivery.impactAt),fromTouch(r.delivery.activationAt));
    }
}
