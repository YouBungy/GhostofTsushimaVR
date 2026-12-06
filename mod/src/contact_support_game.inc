// Called after the arm and fingers have their native controller pose and before scene collision.
#include "contact_support_station.h"
static contact_support_station::Planner supportStation;
static void clearSupportArm(){supportStation={};}
static bool prepareSupportArm(bool held,float pressure){
    if(supportStation.eligible(held,pressure))return true;
    clearSupportArm();return false;
}
static float supportArmTarget(u8* nd,float* pose,int count,u32 worldEpoch,u64 now,
        float desired,float pressure,bool down,const float* directionModel,
        float weight,fbik::Target& target){
    using namespace contact_constraints;
    const auto reset=[&](){supportStation={};return 0.f;};
    if(!nd||!pose||!directionModel||count!=655||!std::isfinite(desired)||desired<8||desired>14||
       !supportStation.eligible(down,pressure)||weight<.999f||!now||!active||worldEpoch!=renderEpoch||
       !owner.matches(rigOwner(nd,count))||!drawn.world.scene||!drawn.tracked.playerBlade||
       !drawn.tracked.weapons||drawn.tracked.holder!=1||!drawn.tracked.hand[1].item||
       !drawn.tracked.time||now<=drawn.tracked.time||now-drawn.tracked.time>100000000ull||
       units!=g_cfg.unitsPerM||!contact_control::hands.load(std::memory_order_relaxed)||
       !contact_control::weapons.load(std::memory_order_relaxed)||!contact_control::enabled.load(std::memory_order_relaxed)||
       g_playFlat||activityBody()||vrin::bowHeld.load()||vrin::thrHeld[0].load()||vrin::thrHeld[1].load()||
       gateW.load()>.001f||!volumes[0].ready||!armsReady.load()||parState.load()<=0)return reset();
    const auto* nodeMatrix=reinterpret_cast<const float*>(nd+0x150);
    contact_pose::Basis basis;V worldDir{};
    if(!basis.set(nodeMatrix,units)||!contact_geometry::normal(basis.worldVector(
                {directionModel[0],directionModel[1],directionModel[2]}),worldDir))return reset();
    auto request=drawn.area;request.time=now;
    auto snap=drawn.world;
    if(!contact_control::service.refreshForPreview(request,snap))return reset();
    const auto& scene=*snap.scene;
    if(!scene.complete||scene.playerOnly||scene.surfaces.empty()||scene.surfaces.size()>64)return reset();
    // The previous accepted snapshot can be one publication behind. Include all
    // possible grip stations in its validation, in the source's own coordinates.
    const int leftJoint=armsD[0].hand;if(leftJoint<0||leftJoint>=count)return reset();
    const float* left=fbik::P(pose,leftJoint);
    const auto wrist=contact_scene::worldPoint({left[0],left[1],left[2]},nodeMatrix,{},units);
    const auto wr=armsD[1].hand;if(wr<0||wr>=count)return reset();
    const auto* right=fbik::P(pose,wr);
    const auto other=contact_scene::worldPoint({right[0],right[1],right[2]},nodeMatrix,{},units);
    if(!down&&length(sub(wrist,other))>=.18f)return reset();
    const V localWrist=sub(wrist,scene.origin);contact_scene::SweptBounds tested;
    tested.include({localWrist,localWrist,.245f,Part::Hand});
    if(!contact_control::service.validAtCommit(snap,request,tested))return reset();
    if(dot(worldDir,sub(wrist,other))<0)worldDir=mul(worldDir,-1.f);
    contact_runtime::Hand hand;
    if(!volumes[0].apply(pose,count,nodeMatrix,units,hand))return reset();
    const float station=supportStation.step(epoch,drawn.tracked.hand[1].item,now,scene,hand,worldDir,desired,down,pressure);
    const float offset=station-desired;
    if(std::fabs(offset)<.001f)return 0.f;
    const auto change=basis.modelVector(mul(worldDir,.01f*offset));
    target.pos[0]+=change.x;target.pos[1]+=change.y;target.pos[2]+=change.z;
    return offset;
}

