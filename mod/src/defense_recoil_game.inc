// Included inside fp, after the contact helpers. The controller and the
// combat sweep are sampled before this last visual operation.
namespace defense_view {
using contact_constraints::V;
struct JointEdit { unsigned joint;float raw[16],shown[16]; };
struct Saved {
    avatar_rig::Owner owner{};const float *buffer=nullptr;u32 epoch=0;
    std::vector<JointEdit> edits;
};
static Saved saved[2];
static unsigned nextSlot=0;
static avatar_rig::Owner sourceOwner{};
static const float *sourcePose=nullptr;
static u32 sourceFrame=0;
static u64 discardThrough=0;
static bool begin(avatar_rig::Owner now,u32 frame,const float *pose,u64 at){
    sourceOwner=now;sourceFrame=frame;sourcePose=pose;
    return g_defenseRecoil.active(at);
}
// A copied animation carries the prior drawn kick. Restore only joints whose
// exact published matrix survived the copy, before body registration or CCD.
static bool restore(u8 *nd,float *pose,int count,u32 epoch){
    const auto who=rigOwner(nd,count);
    for(unsigned attempt=0;attempt<2;++attempt){
        for(const auto &slot:saved){
            if((attempt==0)!=(slot.buffer==pose)||!slot.owner.matches(who)||slot.epoch!=epoch||slot.edits.empty())continue;
            bool matches=true;
            for(const auto &j:slot.edits)if(memcmp(pose+size_t(j.joint)*16,j.shown,64)){matches=false;break;}
            if(!matches)continue;
            for(const auto &j:slot.edits)memcpy(pose+size_t(j.joint)*16,j.raw,64);
            return true;
        }
    }
    return false;
}
static bool clearPath(u8 *nd,const float *pose,const float *candidate,int count,u32 worldEpoch,
                      const float *node,float scale,u64 time){
    const auto &d=contacts::drawn;
    if(!contact_control::enabled.load(std::memory_order_relaxed))return true;
    if(!contact_control::hands.load(std::memory_order_relaxed)&&!contact_control::weapons.load(std::memory_order_relaxed))return true;
    if(!d.scene||!d.world.scene||d.source!=sourcePose||worldEpoch!=contacts::renderEpoch||
       !d.accepted.valid[1]||time<d.shown.time||time-d.tracked.time>100000000ull)return false;
    auto before=d.shown,after=d.shown;
    after.time=std::max<uint64_t>(time,before.time+1);
    if(!contacts::measureDrawn(before,sourcePose,pose,count,node,scale,d.fixed)||
       !contacts::measureDrawn(after,sourcePose,candidate,count,node,scale,d.fixed))return false;
    contact_scene::SweptBounds tested;
    if(!contact_runtime::clearGripPath(before,after,*d.scene,&tested,false,false,0,true))return false;
    if(after.weapons&&legsReady.load()){
        contact_runtime::Output stay{};
        for(unsigned h=0;h<2;++h)stay.valid[h]=after.hand[h].valid;
        const auto who=rigOwner(nd,count);
        contact_avatar::Rig rig{(uintptr_t)nd,before.epoch,after.time,candidate,node,parents,count,armsD,legsD,
            scale,contacts::origin,contact_constraints::Kind::Player,contacts::headOwner.matches(who)?&contacts::headVolume:nullptr,true,
            (after.hand[0].valid?1u:0u)|(after.hand[1].valid?2u:0u)};
        if(!contact_avatar::clearFinal(rig,after,stay))return false;
    }
    auto area=d.area;area.time=after.time;
    return contact_control::service.validAtCommit(d.world,area,tested);
}
static bool applyAt(u8 *nd,float *pose,int count,u32 poseEpoch,bool transition,u64 at,u64 time){
    if(!g_defenseRecoil.active(at))return false;
    const auto who=rigOwner(nd,count);
    SwordPub sword{};
    if(!nd||!pose||!sourceOwner.matches(who))return false;
    if(g_playFlat||transition||activityBody()||vrin::bowHeld.load()||
       vrin::thrHeld[0].load()||vrin::thrHeld[1].load()){
        discardThrough=at;return false;
    }
    // Native defensive blends can cover the spring peak. The VR solver owns
    // this output exactly when it has supplied the hand and the drawn sword.
    // A missing sample skips this palette without consuming a native hit.
    if(!armSolvedJob[1]||swordSnapshot(sword)<0||!sword.owner.matches(who))return false;
    if(sword.state!=sword::S_DRAWN){discardThrough=at;return false;}
    static defense_recoil::Events events{};
    g_defenseRecoil.read(events);
    const V turn=defense_recoil::angleAt(events,who,at,discardThrough);
    const float angle=contact_constraints::length(turn);
    if(angle<.0003f)return false;
    const bool support=sword.twoHand||sword.twoW>.001f;
    if(support&&!armSolvedJob[0])return false;
    contact_pose::Held held[2]{};uint64_t ids[2]{};
    if(!contactItems.held(who,sourceFrame,sourcePose,armsD,held,ids)||!ids[1]||
       !(contactItems.has(1,contact_items::Sword)||contactItems.has(1,contact_items::TrainingSword)))return false;
    const V worldAxis=contact_constraints::mul(turn,1.f/angle);
    static contact_pose::Workspace fit;
    static std::vector<float> trial;
    const float *node=(const float*)(nd+0x150);
    const float scale=g_cfg.unitsPerM;
    contact_pose::Basis basis;if(!basis.set(node,scale))return false;
    V modelAxis;
    if(!contact_geometry::normal(basis.modelVector(worldAxis),modelAxis))return false;
    const float axis[3]={modelAxis.x,modelAxis.y,modelAxis.z};
    if(contact_control::enabled.load(std::memory_order_relaxed)&&
       (contact_control::weapons.load(std::memory_order_relaxed)||contact_control::hands.load(std::memory_order_relaxed))){
        const auto &d=contacts::drawn;
        if(!d.scene||!d.world.scene||d.source!=sourcePose||poseEpoch!=contacts::renderEpoch||
           !d.accepted.valid[1]||time<d.shown.time||time-d.tracked.time>100000000ull)return false;
    }
    const auto poseAt=[&](float fraction){
        const auto rotation=fbik::axisAngle(axis,angle*fraction);
        if(!fit.pivotGrasp(trial,pose,count,parents,armsD,held,1,support,node,scale,g_armBodyA,rotation,
                           worldAxis,0))return false;
        const auto a=fbik::P(pose,armsD[1].hand),b=fbik::P(trial.data(),armsD[1].hand);
        if(basis.metres(contact_constraints::length({b[0]-a[0],b[1]-a[1],b[2]-a[2]}))>.012f)return false;
        return clearPath(nd,pose,trial.data(),count,poseEpoch,node,scale,time);
    };
    const float fraction=cyberpunk_visual_contact::clearFraction(poseAt);
    if(fraction*angle<.0003f|| (fraction<1.f && !poseAt(fraction)))return false;
    Saved *slot=nullptr;
    for(auto &s:saved)if(s.buffer==pose){slot=&s;break;}
    if(!slot)slot=&saved[nextSlot++%2];
    slot->buffer=pose;slot->owner=who;slot->epoch=poseEpoch;slot->edits.clear();
    for(int i=0;i<count;++i){
        auto *raw=pose+size_t(i)*16;const auto *shown=trial.data()+size_t(i)*16;
        if(!memcmp(raw,shown,64))continue;
        slot->edits.emplace_back();auto &change=slot->edits.back();change.joint=unsigned(i);
        memcpy(change.raw,raw,64);memcpy(change.shown,shown,64);memcpy(raw,shown,64);
    }
    if(slot->edits.empty())return false;
    g_defenseRecoil.noteShown(events,who,at,discardThrough);
    return true;
}
static bool apply(u8 *nd,float *pose,int count,u32 poseEpoch,bool transition,u64 at){
    return applyAt(nd,pose,count,poseEpoch,transition,at,contact_control::nowNs());
}
}
