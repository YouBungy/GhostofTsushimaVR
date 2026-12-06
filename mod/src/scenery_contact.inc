// Included inside fp::contacts after the physics observer. Native object pointers
// are opaque identities here, retained for at most one physical stroke.
static scenery_strike::Ledger sceneryLedger;
static std::mutex sceneryMutex;
static std::atomic<bool> sceneryPending{false};
static std::atomic<u64> sceneryContinuity{1};
static std::mutex probeMutex;
static scenery_probe::Batch probeQueue[6]{};
static unsigned probeRead=0,probeCount=0;
static std::atomic<unsigned> probeAvailable{0},probeBonks{0},probeCreated{0},probeNoMotion{0},probeReplaced{0};
static void offerSceneryProbe(const scenery_probe::Batch &batch){
    if(!batch.count)return;
    std::unique_lock<std::mutex> lock(probeMutex,std::try_to_lock);
    if(!lock.owns_lock()){++probeReplaced;return;}
    if(probeCount==6){probeRead=(probeRead+1)%6;--probeCount;++probeReplaced;}
    probeQueue[(probeRead+probeCount)%6]=batch;++probeCount;
    probeAvailable.store(probeCount,std::memory_order_release);++probeCreated;
}
static bool popSceneryProbe(u64 now,scenery_probe::Batch &out){
    if(!probeAvailable.load(std::memory_order_acquire))return false;
    std::unique_lock<std::mutex> lock(probeMutex,std::try_to_lock);
    if(!lock.owns_lock())return false;
    while(probeCount){
        const auto &b=probeQueue[probeRead];probeRead=(probeRead+1)%6;--probeCount;
        probeAvailable.store(probeCount,std::memory_order_release);
        if(b.rig==rigEpoch.load()&&b.continuity==sceneryContinuity.load()&&now>=b.at&&now-b.at<=scenery_strike::lifetimeMs){out=b;return true;}
        ++probeReplaced;
    }
    return false;
}
static bool bladePreviouslyOutside(const contact_runtime::Hand &hand,const contact_scene::Surface &surface,const contact_scene::Scene &scene,float units){
    using namespace contact_constraints;
    const bool round=surface.form==contact_scene::Form::Ellipsoid&&surface.ellipsoid.valid;
    if(!surface.solidTree&&!round)return false;
    contact_mesh::Bounds box{};
    if(surface.solidTree)for(unsigned i=0;i<8;++i){
        const auto &shape=*surface.solidTree;
        const V p=contact_scene::worldPoint({i&1?shape.maximum.x:shape.minimum.x,i&2?shape.maximum.y:shape.minimum.y,
            i&4?shape.maximum.z:shape.minimum.z},shape.world,{},units);
        if(!finite(p))return false;
        box=i?contact_mesh::merge(box,{p,p}):contact_mesh::Bounds{p,p};
    }
    bool steel=false;
    for(unsigned i=0;i<hand.weapons;++i){
        const auto &part=hand.weapon[i];
        if(part.gripHardware)continue;
        steel=true;float fraction=0;
        const float radius=part.radius+length(part.halfWidth)+.002f;
        if(!round){
            if(!contact_mesh::intersects(box,part.a,part.b,radius,1.f,fraction))continue;
            if(!surface.traceSolid&&!surface.wholeSolidMesh){
                if(!scene.contains({part.a,part.b,radius,Part::Weapon}))return false;
                const auto &shape=*surface.solidTree;
                contact_bsp::Result center;
                if(contact_bsp::candidate(contact_shape_snapshot::Snapshot::readPlane,surface.solidTree.get(),shape.root,
                    sub(part.a,scene.origin),sub(part.b,scene.origin),0,center)!=contact_bsp::ResultCode::Ok||
                    center.startsInside||center.touching)return false;
            }
        }
        contact_geometry::Touch hit{};
        const contact_constraints::Sweep query{sub(part.a,scene.origin),sub(part.b,scene.origin),radius,Part::Weapon};
        if(surface.sweep(query,hit)!=contact_geometry::Status::Miss)return false;
    }
    return steel;
}
static void commitSceneryContacts(const scenery_strike::TrialContacts &observed){
    if(!observed.count)return;
    std::unique_lock<std::mutex> lock(sceneryMutex,std::try_to_lock);
    if(!lock.owns_lock())return;
    for(unsigned i=0;i<observed.count;++i){
        const auto &c=observed.contacts[i];
        sceneryLedger.arm(c.hit,c.approach,c.relative,true);
    }
    sceneryPending.store(true,std::memory_order_release);
}
static void sceneryContacts(const contact_runtime::Frame &nowFrame,const contact_runtime::Frame &before,
                            const contact_scene::Scene &scene,const contact_scene::Scene &older,const contact_constraints::Result &result,
                            const float *oldNode,const float *node,float scale,u64 now,scenery_strike::TrialContacts *trial=nullptr){
    using namespace contact_constraints;
    const u64 stroke=nowFrame.time; // first measured crossing from separated steel, independent of combat input
    if(!stroke||!nowFrame.playerBlade||rigKind.load()!=655||before.epoch!=nowFrame.epoch||before.holder!=nowFrame.holder||!before.playerBlade||
       !before.hand[before.holder].item||before.hand[before.holder].item!=nowFrame.hand[nowFrame.holder].item||
       !older.complete||!scene.complete||before.time>=nowFrame.time||nowFrame.time-before.time>100000000ull)return;
    const float dt=float(nowFrame.time-before.time)*1e-9f;
    const auto originAt=[&](const float *m){return V{m[12]/scale,m[13]/scale,m[14]/scale};};
    for(unsigned i=0;i<result.bladeWorldCount;++i){
        const auto &h=result.bladeWorld[i];
        if(!h.known||!std::isfinite(h.speed)||h.speed<scenery_strike::minimumSpeed||!std::isfinite(h.inwardWorldSpeed))continue;
        const V point{h.point[0],h.point[1],h.point[2]},normal{h.normal[0],h.normal[1],h.normal[2]};
        if(!finite(point)||!unit(normal))continue;
        contact_pose::Basis current,previous;
        if(!current.set(node,scale)||!previous.set(oldNode,scale))return;
        const V previousPoint=add(originAt(oldNode),previous.worldVector(current.modelVector(sub(point,originAt(node)))));
        const float relative=h.inwardWorldSpeed+dot(sub(point,previousPoint),normal)/dt;
        if(!std::isfinite(relative)||relative<scenery_strike::minimumSpeed)continue;
        for(const auto &s:scene.surfaces){
            if(!s||s->id!=h.surface||s->kind!=Kind::World||!s->sceneryOwner()||!s->sceneryShape()||s->sceneryRow()<0)continue;
            const auto prior=std::find_if(older.surfaces.begin(),older.surfaces.end(),[&](const auto &o){
                return o&&o->id==s->id&&o->sceneryOwner()==s->sceneryOwner()&&o->sceneryShape()==s->sceneryShape()&&
                       o->sceneryRow()==s->sceneryRow()&&o->kind==s->kind;
            });
            if(prior==older.surfaces.end()||!bladePreviouslyOutside(before.hand[before.holder],**prior,older,scale))break;
            scenery_strike::Hit observation{s->sceneryOwner(),rigEpoch.load(),stroke,sceneryContinuity.load(),now,{point.x,point.y,point.z}};
            observation.collider=s->id;observation.shape=s->sceneryShape();observation.row=s->sceneryRow();
            if(trial)trial->add(observation,h.speed,relative);
            else {
                scenery_strike::TrialContacts immediate;
                immediate.add(observation,h.speed,relative);
                commitSceneryContacts(immediate);
            }
            break;
        }
    }
}
static bool takeSceneryContact(u64 now,scenery_strike::Hit &out){
    if(!sceneryPending.load(std::memory_order_acquire))return false;
    std::unique_lock<std::mutex> lock(sceneryMutex,std::try_to_lock);
    if(!lock.owns_lock())return false;
    if(sceneryLedger.take(rigEpoch.load(),sceneryContinuity.load(),now,out))return true;
    sceneryPending.store(false,std::memory_order_release);return false;
}
