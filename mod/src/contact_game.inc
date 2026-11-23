// Included inside fp, after the existing pose helpers. Session-only hand
// contacts can carry swords positively published by this job's pose helpers.
// The owner excludes bows and throwables, including hand-driven corrections.
namespace contacts {
static contact_runtime::Resolver resolver;
static contact_service::Service::Snapshot captured;
static contact_pose::Workspace workspace;
static contact_avatar::Builder body;
static contact_avatar::Head headVolume;
static avatar_rig::Owner headOwner{};
static contact_avatar::HandVolume volumes[2];
static avatar_rig::Owner owner{};
static u64 epoch=0,tick=0,lastTime=0;static u32 renderEpoch=0;
static bool active=false;static float units=0;
static contact_constraints::V origin{},lastNode{};
// A repeated job on an already edited pose is not a new controller sample.
// Use exact pose/frame identity for that case, not a coarse wall-clock bucket.
static std::vector<float> appliedPose;
static const float *appliedBuffer=nullptr;
static u32 appliedFrame=0;static float appliedNode[16]{};
static bool appliedHands=false,appliedWeapons=false,appliedSupport=false;
static void beforeHead(u8 *nd,const float *pose,int count,int neck,int head,bool copied,int stableAncestor){
    if(!contact_control::enabled.load(std::memory_order_relaxed)){headOwner={};headVolume={};return;}
    if(copied)return; // reused stereo poses never recapture collapsed head data
    headOwner={};
    if(nd&&parState.load()>0&&stableAncestor>=0&&headVolume.capture(pose,count,parents,neck,head,
        (const float*)(nd+0x150),g_cfg.unitsPerM,stableAncestor))headOwner=rigOwner(nd,count);
}
static void quiet(u64 now){
    for(int h=0;h<2;++h)vrin::contactFeedbackFrame(h,now,epoch,true,false,nullptr,0);
}
static void clear(u64 now){
    appliedBuffer=nullptr;captured={};
    if(!active)return;active=false;resolver.reset();body.reset();volumes[0]={};volumes[1]={};lastTime=0;
    contact_control::service.submit({});
    for(int h=0;h<2;++h)vrin::contactFeedbackFrame(h,now,epoch,false,false,nullptr,0);
}
static bool applyAt(u8 *nd,float *pose,int count,u32 worldEpoch,bool transition,u64 time){
    const bool handOn=contact_control::hands.load(std::memory_order_relaxed);
    const bool weaponRequested=contact_control::weapons.load(std::memory_order_relaxed);
    if((!handOn&&!weaponRequested)||!contact_control::enabled.load(std::memory_order_relaxed)){
        if(active)clear(GetTickCount64());return false;
    }
    const u64 now=GetTickCount64();
    if(!time){clear(now);return false;}
    contact_control::stage=1; // excluded held item
    if(vrin::bowHeld.load()||vrin::thrHeld[0].load()||vrin::thrHeld[1].load()){
        clear(now);return false;
    }
    SwordPub sword;const int have=swordSnapshot(sword);
    contact_control::stage=2; // publication / ownership / pose gates
    const bool publication=have>=0&&sword.owner.matches(rigOwner(nd,count));
    const bool empty=publication&&sword.state==sword::S_SHEATHED&&
        sword.holdW[0]<.01f&&sword.holdW[1]<.01f&&!vrin::bowHeld.load()&&
        !vrin::thrHeld[0].load()&&!vrin::thrHeld[1].load();
    const bool heldSword=publication&&!vrin::bowHeld.load()&&sword.state==sword::S_DRAWN&&
        (contactItems.has(1,contact_items::Sword)||contactItems.has(1,contact_items::TrainingSword));
    // Only the positively held katana/training sword has collision volumes.
    const bool weaponOn=weaponRequested&&heldSword;
    if(g_playFlat||transition||activityBody()||(!empty&&!heldSword)||(!handOn&&!weaponOn)||
       !armsReady.load()||!legsReady.load()||
       parState.load()<=0||fingState.load()!=1||gateW.load()>.001f||!nd||!pose||
       !armSolvedJob[0]||!armSolvedJob[1]||armW[0].load()<.999f||armW[1].load()<.999f){clear(now);return false;}
    using namespace contact_constraints;
    contact_control::stage=3; // coordinates / continuity
    const auto current=rigOwner(nd,count);const float *nodeMatrix=(const float*)(nd+0x150);
    const V position{nodeMatrix[12],nodeMatrix[13],nodeMatrix[14]};const float scale=g_cfg.unitsPerM;
    if(!finite(position)||!std::isfinite(scale)||scale<=0){clear(now);return false;}
    if(!active||!owner.matches(current)||worldEpoch!=renderEpoch||units!=scale||time<lastTime||
       time-lastTime>250000000ull||length(sub(position,lastNode))>scale*2.f){
        clear(now);active=true;++epoch;owner=current;renderEpoch=worldEpoch;units=scale;
        origin=position;resolver.reset();body.reset();lastTime=0;
    }
    // A fresh raw pose in the same uptime-millisecond still needs contact.
    // Conversely, never apply a correction twice to identical completed output.
    if(time-lastTime<=100000000ull&&appliedBuffer==pose&&appliedFrame==frameCtr()&&
       appliedHands==handOn&&appliedWeapons==weaponOn&&appliedSupport==(heldSword&&sword.twoW>.001f)&&
       appliedPose.size()==size_t(count)*16&&
       !memcmp(appliedNode,nodeMatrix,64)&&!memcmp(appliedPose.data(),pose,size_t(count)*64))return false;
    if(time==lastTime)return false;
    appliedBuffer=nullptr;
    lastTime=time;lastNode=position;
    contact_runtime::Frame frame;frame.epoch=epoch;frame.tick=++tick;frame.time=time;frame.hands=handOn;frame.weapons=weaponOn;
    for(int h=0;h<2;++h){
        contact_control::stage=4+h; // hand volume
        if(!volumes[h].ready&&!volumes[h].capture(pose,count,parents,fingD[h],nodeMatrix,scale)){clear(now);return false;}
        if(!volumes[h].apply(pose,count,nodeMatrix,scale,frame.hand[h])){clear(now);return false;}
    }
    contact_pose::Held held[2]{};uint64_t item[2]{};
    contact_control::stage=6; // item publication / geometry
    if(!empty){
        if(!contactItems.held(current,frameCtr(),pose,armsD,held,item)){clear(now);return false;}
        frame.support=heldSword&&sword.twoW>.001f;
        frame.holder=1;
        for(unsigned h=0;h<2;++h)frame.hand[h].item=item[h];
        if(weaponOn&&!contactItems.geometry(pose,nodeMatrix,scale,frame)){++contact_control::refused;clear(now);return false;}
    }
    V minimum=frame.hand[0].palm,maximum=minimum;
    for(const auto &hand:frame.hand){
        contact_runtime::Group group;if(!group.append(hand,frame.hands,frame.weapons)){clear(now);return false;}
        for(unsigned i=0;i<group.count;++i)for(unsigned axis=0;axis<3;++axis){const auto &point=group.points[i];
            (&minimum.x)[axis]=std::min((&minimum.x)[axis],(&point.position.x)[axis]-point.radius-.85f);
            (&maximum.x)[axis]=std::max((&maximum.x)[axis],(&point.position.x)[axis]+point.radius+.85f);
        }
    }
    contact_service::Request request{epoch,time,0,(uintptr_t)heroPtr(),(uintptr_t)nd,scale,origin,mul(minimum,scale),mul(maximum,scale)};
    contact_control::stage=7; // native acquisition / worker preparation
    const auto access=contact_control::service.acquire(request,captured);
    if(access==contact_service::Service::Access::Rejected){resolver.reset();quiet(now);return false;}
    if(access!=contact_service::Service::Access::Busy)++contact_control::requests;
    if(!contact_control::service.valid(captured,request)){++contact_control::missing;resolver.reset();quiet(now);return false;}
    auto scene=std::make_shared<contact_scene::Scene>(*captured.scene);
    contact_control::stage=8; // own body geometry
    const contact_avatar::Rig rig{(uintptr_t)nd,epoch,time,pose,nodeMatrix,parents,count,armsD,legsD,scale,origin,Kind::Player,
        headOwner.matches(current)?&headVolume:nullptr};
    unsigned deferredArms=0;
    if(weaponOn){
        if(frame.support)deferredArms=3;
        else for(unsigned h=0;h<2;++h)if(frame.hand[h].valid&&(handOn||frame.hand[h].weapons))deferredArms|=1u<<h;
    }
    if(!body.append(rig,*scene,deferredArms)){++contact_control::refused;resolver.reset();quiet(now);return false;}
    const auto output=resolver.step(frame,scene);
    contact_control::stage=9; // solver / final pose
    struct FinalCheck {contact_avatar::Rig rig;const contact_runtime::Frame *frame;const contact_runtime::Output *output;
        const contact_service::Request *request;bool weapon;};
    FinalCheck final{rig,&frame,&output,&request,weaponOn};
    const auto validate=+[](void *opaque,const float *finalPose,int finalCount){
        auto &v=*static_cast<FinalCheck*>(opaque);auto bodyRig=v.rig;bodyRig.pose=finalPose;bodyRig.count=finalCount;
        return contact_control::service.valid(captured,*v.request)&&
            (!v.weapon||contact_avatar::clearFinal(bodyRig,*v.frame,*v.output));
    };
    const auto applied=workspace.apply(pose,count,parents,armsD,held,nodeMatrix,scale,g_armBodyA,output,frame.support,
        validate,&final);
#ifdef CONTACT_VALIDATION_TRACE
    if(weaponOn)fprintf(stderr,"contact: valid %d/%d delta %.5f %.5f %.5f hits %u accepted %d moved %d\n",
        output.valid[0],output.valid[1],output.translation[1].x,output.translation[1].y,output.translation[1].z,
        output.contact[1].count,applied.accepted,applied.moved[1]);
#endif
    ++contact_control::solved;
    contact_control::stage=applied.accepted?10:11;
    if(!applied.accepted){++contact_control::refused;resolver.reset();}
    else {
        appliedPose.assign(pose,pose+size_t(count)*16);appliedBuffer=pose;
        appliedFrame=frameCtr();memcpy(appliedNode,nodeMatrix,64);
        appliedHands=handOn;appliedWeapons=weaponOn;appliedSupport=frame.support;
    }
    for(int h=0;h<2;++h)vrin::contactFeedbackFrame(h,now,epoch,true,applied.accepted&&output.valid[h],
        output.contact[h].contacts,output.contact[h].count);
    if(applied.moved[0]||applied.moved[1]){++contact_control::moved;return true;}
    return false;
}
static bool apply(u8 *nd,float *pose,int count,u32 worldEpoch,bool transition){
    return applyAt(nd,pose,count,worldEpoch,transition,
        contact_control::enabled.load(std::memory_order_relaxed)?contact_control::nowNs():0);
}
}
