// One bounded summary, with the samples either side of the worst mismatch.
// All XYZ distances are centimetres. Changes in direction are unit chord x 57.3.
static void observeGripPath(u8 *nd,float *pose,int cnt,const SwordPoseInput& job,const wipe::SteelAnchor* steel,
                            int64_t handTime,u32 epoch,bool recoil,u64 now){
    using namespace contact_constraints;
    static grip_trace::Watch watch;
    const auto& sp=job.value;
    if(cnt!=655||job.index<0||sp.state!=sword::S_DRAWN||sp.looseBlade||sp.drawSample<=0||
       !sp.owner.matches(rigOwner(nd,cnt))){watch.clear();return;}
    auto gap=[&](){
        watch.lost();
        static u64 lastInfo=0;
        if(now>=lastInfo+2000){
            logf("GRIP PATH: incomplete pose, sample=%lld arm=%lld captured=%lld joint=%d fist=%d",
                 (long long)sp.drawSample,(long long)handTime,(long long)job.arms.sourceTime,
                 steel?steel->root:-1,fistMOk[1]?1:0);
            lastInfo=now;
        }
    };
    const auto *world=*(float**)(nd+0x278);
    const float *N=(const float*)(nd+0x150);
    const int j=armsD[1].hand;const float cm=g_cfg.unitsPerM*.01f;
    if(!steel||!world||steel->root<0||steel->root>=cnt||!fistMOk[1]||j<0||j>=cnt||
       !armsReady.load()||!(cm>0)||job.arms.sourceTime!=sp.drawSample){gap();return;}
    const auto model=fing::mul(fing::fromPose(world+(size_t(steel->root)+1)*16),steel->modelFromRoot);
    float m[16];fing::toPose(model,m);
    const V origin{N[12],N[13],N[14]};
    auto point=[&](V p){return contact_scene::worldPoint(p,m,origin,cm);};
    const auto a=point({0,-.40f,6.68f}),b=point({0,2.80f,-19.38f}),rail=sub(b,a);
    const auto& local=fistGl[1];
    grip_trace::Pose p;
    p.fist=contact_scene::worldPoint({local[0],local[1],local[2]},world+(size_t(j)+1)*16,origin,cm);
    p.tip=point(contact_items::adultSteelTip);const auto axis=sub(p.tip,point(contact_items::adultSteelGuard));
    if(!(length(axis)>10 && dot(rail,rail)>1)){gap();return;}
    p.axis=mul(axis,1.f/length(axis));
    const float t=std::clamp(dot(sub(p.fist,a),rail)/dot(rail,rail),0.f,1.f);
    if(steel->approach.foreCm>0){
        const auto& rawPose=steel->approach.pose;
        const auto& end=rawPose.tip;const auto& start=rawPose.guard;
        const V pre{end[0]-start[0],end[1]-start[1],end[2]-start[2]};
        if(length(pre)>10)p.beforeContact=mul(pre,1.f/length(pre));
    }
    p.offHilt=length(sub(p.fist,add(a,mul(rail,t))));
    const auto& controller=job.arms.sourceGrip[1].p;
    p.input={controller[0]*100.f,controller[1]*100.f,controller[2]*100.f};
    const auto correction=catchFor(sp.ref,N,jobTurnNow,false);
    float target[3],raw[3],weighted[3];
    correction.P(sp.rawG[1],target);correction.D(sp.bladeW,raw);correction.D(sp.katAx,weighted);
    p.target=mul(sub(V{target[0],target[1],target[2]},origin),1.f/cm);
    p.aim={raw[0],raw[1],raw[2]};p.weighted={weighted[0],weighted[1],weighted[2]};
    p.sample=sp.drawSample;p.arm=handTime>0?handTime:0;p.rig=sp.owner.epoch;p.epoch=epoch;p.origin=sp.sourceRecenter;
    p.flags=(sp.twoHand?1u:0u)|(recoil?2u:0u);
    if(contact_stereo::frozenView(g_freezeNow.load(std::memory_order_relaxed)!=0,g_zPhase.load(std::memory_order_relaxed)))
        p.flags|=128u;
    const auto& d=contacts::drawn;
    if(d.source==pose && d.sourceFrame==frameCtr()){
        const auto& hit=d.accepted.contact[1];
        p.path=d.accepted.gripPath;p.blocked=d.accepted.blockedBody;
        p.flags|=(hit.nonWorldContact?4u:0u)|((hit.worldWeapon||hit.worldHand)?8u:0u)|
                 (d.accepted.crossedUnresolved?16u:0u)|(d.gripReturning?32u:0u)|(d.accepted.valid[1]?64u:0u);
    }
    if(!watch.sample(p,now))return;
    char lines[750]{};size_t used=0;
    for(const auto& r:{watch.prior,watch.peak,watch.after}){
        if(!r.time)continue;
        int n=snprintf(lines+used,sizeof(lines)-used," | %llu dt%.1f raw%.1f want%.1f hand%.1f tip%.1f err%.1f hilt%.1f turn%.1f weight%.1f shown%.1f skew%.1f flags%x pre%.1f path%u body%u",
            (unsigned long long)r.time,r.dt,r.raw,r.want,r.hand,r.tip,r.err,r.hilt,r.turn,r.weighted,r.shown,r.skew,r.flags,r.pre,r.path,r.blocked);
        if(n<0||size_t(n)>=sizeof(lines)-used)break;
        used+=size_t(n);
    }
    logf("GRIP PATH: samples=%u repeat=%u missing=%u mixed=%u held=%u longest=%u partner=%u maxPartnerDelta=%.2f (ms/cm/angle chord)%s",
         watch.n,watch.repeats,watch.missing,watch.async,watch.angularHolds,watch.longest,watch.pairs,watch.pairDelta,lines);
    watch.emitted(now);
}
