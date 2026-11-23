// Only the ordinary worker reads native clock memory or formats trace output.
static void tutorialTraceTick(u64 now) {
    if(!tutorial_trace::pending.load())return;
    static u64 clockAt=0;
    if(tutorial_trace::active(now) && (!clockAt || now<clockAt || now-clockAt>=100)) {
        clockAt=now;
        tutorial_trace::Record r{};r.ms=now;r.kind=tutorial_trace::Clock;
        // Worker observations are asynchronous labels, not one coherent native
        // game-tick transaction. Never infer exact task ownership from this row.
        r.owner=(u64)fp::heroPtr();r.rig=fp::rigEpoch.load();r.frame=frameCtr();r.epoch=g_renderEpoch.load();
        r.words[0]=g_jinMode.load();r.words[1]=ui::worldMode.load();
        r.flags=(ui::pausedTick.load()?1u:0u)|(ui::loadingTick.load()?2u:0u)|(g_flatRender.load()?4u:0u)|(g_cineCur.load()?8u:0u)|(g_playFlat?16u:0u);
        float c[0xf4/4]{};
        if(g_base && gv_safe_copy(c,g_base+RVA_CLOCK,sizeof c)) {
            r.flags|=32u;memcpy(r.data,c+0x84/4,28*sizeof(float));
            r.data[28]=c[10];r.data[29]=c[12];r.data[30]=fp::speedMs.load();
        }
        tutorial_trace::push(r);
    }
    tutorial_trace::Record records[32];const auto batch=tutorial_trace::take(now,records,32);
    for(u32 i=0;i<batch.count;++i){const auto&r=records[i];
        char values[640]{};int n=0;const int count=r.kind==tutorial_trace::Clock?31:r.kind==tutorial_trace::Pad?12:r.kind==8||r.kind==9?4:r.kind==11?32:r.kind==12?16:r.kind==13?6:0;
        for(int j=0;j<count && n<(int)sizeof(values)-24;++j)n+=snprintf(values+n,sizeof(values)-n," %g",r.data[j]);
        logf("TUTORIAL TRACE s=%u kind=%u ms=%llu actor=%llx rig=%llu frame=%u epoch=%u flags=%x id=%llx object=%llx sampleAt=%llu words=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u data:%s",
            batch.session,r.kind,(unsigned long long)r.ms,(unsigned long long)r.owner,(unsigned long long)r.rig,r.frame,r.epoch,r.flags,
            (unsigned long long)r.id,(unsigned long long)r.object,(unsigned long long)r.sampleAt,r.words[0],r.words[1],r.words[2],r.words[3],r.words[4],r.words[5],r.words[6],r.words[7],r.words[8],r.words[9],values);
    }
    if(batch.finished)logf("TUTORIAL TRACE END s=%u accepted=%u dropped=%llu truncated=%d start=%llu planned=%llu ended=%llu first=%llu last=%llu reason=%u (no task identity or idle target selector; clock rows asynchronous)",batch.session,batch.accepted,(unsigned long long)batch.lost,batch.lost?1:0,(unsigned long long)batch.start,(unsigned long long)batch.planned,(unsigned long long)now,(unsigned long long)batch.first,(unsigned long long)batch.last,batch.reason);
}
