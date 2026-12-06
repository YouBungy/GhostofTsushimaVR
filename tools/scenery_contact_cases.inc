// Uses the production contact adapter and the same pose fixture as contact_game_test.
static void testDoorProbe(){
    using namespace contact_constraints;
    constexpr uintptr_t vt=0x140000000ull+0x1275698,known=0x618569291a1aull;
    alignas(16) unsigned char actor[0x500]{},definition[0x300]{},table[32]{},rows[0x70]{},members[80]{},shape[0xb0]{},binding[32]{},reg[40]{};
    const auto write=[](void *p,int off,const auto &v){std::memcpy((uint8_t*)p+off,&v,sizeof v);};
    const auto read=[](uintptr_t p,void *dst,size_t n){if(!p)return false;std::memcpy(dst,(void*)p,n);return true;};
    write(actor,0,vt);write(actor,0x28,(uintptr_t)definition);write(definition,0x2d8,(uintptr_t)table);write(table,0,(uintptr_t)rows);
    write(table,8,1);write(rows,0,known);write(actor,0x318,(uintptr_t)members);write(actor,0x320,1);write(binding,0x10,(uintptr_t)actor);
    write(members,0,(uintptr_t)shape);write(members,0x10,(uintptr_t)binding);write(members,0x18,(uintptr_t)actor+0x150);
    write(shape,0x9c,-1);std::memcpy(reg,members,40);
    scenery_recipient::Target target;
    assert(scenery_recipient::find(read,(uintptr_t)reg,vt,target)&&target.actor==(uintptr_t)actor&&
           target.member==(uintptr_t)members&&target.shape==(uintptr_t)shape&&target.row==0);
    write(table,8,2);assert(!scenery_recipient::find(read,(uintptr_t)reg,vt,target));
    write(shape,0x9c,1);assert(scenery_recipient::find(read,(uintptr_t)reg,vt,target)&&target.row==1);
    write(reg,0x18,(uintptr_t)actor+0x160);assert(!scenery_recipient::find(read,(uintptr_t)reg,vt,target));
    std::memcpy(reg,members,40);std::memcpy(members+40,members,40);write(actor,0x320,2);
    assert(!scenery_recipient::find(read,(uintptr_t)reg,vt,target));
    // The native key resolver uses the first exact member. An unlabelled shell
    // can point at one row of a compound prop without borrowing a nearby actor.
    alignas(16) unsigned char shell[0xb0]{};
    constexpr uint64_t contactKey=0x801a34;
    write(members+40,0,(uintptr_t)shell);write(shape,0x70,contactKey);write(shell,0x70,contactKey);
    write(shell,0x9c,-1);
    assert(scenery_recipient::find(read,(uintptr_t)(members+40),vt,target,false)&&
           target.row==1&&target.member==(uintptr_t)(members+40)&&target.shape==(uintptr_t)shell);
    write(shell,0x70,uint64_t(123));assert(!scenery_recipient::find(read,(uintptr_t)(members+40),vt,target,false));
    write(shell,0x70,contactKey);write(shape,0x9c,-1);write(shell,0x9c,1);
    assert(!scenery_recipient::find(read,(uintptr_t)members,vt,target,false)); // no later-row substitution
    write(table,8,1);assert(!scenery_recipient::find(read,(uintptr_t)members,vt,target,false)); // even on a single-row prop
    std::array<float,16> root{};for(unsigned k=0;k<4;++k)root[k*5]=1;
    for(unsigned hz:{72u,90u,120u}){
        contact_runtime::Frame a{},b{};
        a.time=1000000000ull;a.epoch=5;a.playerBlade=true;
        auto &h=a.hand[1];h.valid=true;h.item=678;h.weapons=1;
        h.weapon[0].a={9.94f,-.34f,0};h.weapon[0].b={9.94f,.34f,0};h.weapon[0].radius=.006f;
        b=a;b.time+=1000000000ull/hz;b.hand[1].weapon[0].a.x+=.09f;b.hand[1].weapon[0].b.x+=.09f;
        scenery_probe::Batch probes;
        scenery_probe::paths(probes,a,a,b,root.data(),root.data(),100,12,4,200);
        assert(probes.count>1&&probes.count<=32);
        const auto &p=probes.paths[0];
        segment_query::Hit shell{},panel{};
        shell.touching=panel.touching=true;shell.normal[0]=panel.normal[0]=-1;
        shell.collider=100;panel.collider=200;shell.fraction=.5f;panel.fraction=.65f;
        scenery_probe::Selection best;
        scenery_probe::consider(best,p,0,shell,panel,100);
        assert(!best.found); // independently measured wall in front
        scenery_probe::consider(best,p,0,shell,panel,100,true);
        assert(best.found); // same door physically struck, visible shell covers another of its rows
        panel.fraction=shell.fraction;best={};scenery_probe::consider(best,p,0,shell,panel,100);
        assert(best.found); // co-planar registered damage skin and world shell
        panel.fraction=0;best={};scenery_probe::consider(best,p,0,shell,panel,100,true);assert(!best.found);
        panel.fraction=.5f;panel.normal[0]=0;panel.normal[1]=1;best={};
        scenery_probe::consider(best,p,0,shell,panel,100,true);assert(!best.found);
        scenery_probe::Batch slow;b.hand[1].weapon[0].a.x=a.hand[1].weapon[0].a.x+.005f;b.hand[1].weapon[0].b.x=b.hand[1].weapon[0].a.x;
        scenery_probe::paths(slow,a,a,b,root.data(),root.data(),100,12,4,200);assert(!slow.count);
    }
    puts("PASS: contact-only native door probe, exact registered/compound owners, occlusion, resting, drag and slow bonks");
}
static void testRegionalDoorCrossing(){
    using namespace contact_constraints;
    contact_shape_snapshot::Snapshot snapshot;
    snapshot.collider=200;snapshot.shape=300;snapshot.owner=400;snapshot.sceneryRow=0;
    snapshot.root=0;snapshot.minimum={-100,-300,-300};snapshot.maximum={100,300,300};
    snapshot.nodes={{0,1,-1},{1,2,-1},{2,3,-1},{3,4,-1},{4,5,-1},{5,-1,-1}};
    snapshot.planes={{{1,0,0},2},{{-1,0,0},0},{{0,1,0},250},{{0,-1,0},250},{{0,0,1},250},{{0,0,-1},250}};
    float node[16]{};
    for(unsigned i=0;i<4;++i){snapshot.world[i*5]=1;node[i*5]=1;}
    snapshot.world[12]=1000;
    const V nativeRegion[2]={{790,-120,-120},{1210,120,120}};
    auto surface=std::make_shared<contact_scene::Surface>();
    assert(contact_scene::solid(snapshot,{},100,*surface,nativeRegion));
    assert(!surface->traceSolid&&!surface->wholeSolidMesh);
    contact_scene::Scene scene;scene.epoch=3;scene.complete=true;scene.minimum={8,-1,-1};scene.maximum={12,1,1};
    scene.surfaces.push_back(surface);
    for(unsigned hz:{72u,90u,120u}){
        contact_constraints::State state;
        const auto dt=1000000000ull/hz;
        Point tip{{9.97f,0,0},.005f,Part::Weapon};
        Frame motion{scene.epoch,1000000000,true,true,true,&tip,1};
        contact_scene::QueryContext context{&scene,scene.epoch,motion.sample,true,true};
        const auto advance=[&](){context.time=scene.time=motion.sample;return state.step(motion,contact_scene::query,&context);};
        advance(); motion.sample+=dt; assert(advance().valid);
        contact_runtime::Frame before{},after{};
        before.epoch=after.epoch=scene.epoch;before.holder=after.holder=1;before.playerBlade=after.playerBlade=true;
        before.time=motion.sample;after.time=motion.sample+dt;
        before.hand[1].item=after.hand[1].item=123;before.hand[1].weapons=1;
        auto &steel=before.hand[1].weapon[0];steel.a={9.24f,0,0};steel.b=tip.position;steel.radius=tip.radius;
        tip.position.x+=.06f;motion.sample+=dt;
        const Result hit=advance();
        assert(hit.valid&&hit.bladeWorldCount==1&&hit.bladeWorld[0].surface==snapshot.collider&&hit.bladeWorld[0].speed>=scenery_strike::minimumSpeed);
        fp::contacts::sceneryLedger={};fp::contacts::sceneryPending=false;
        scenery_strike::TrialContacts trial;scenery_strike::Hit observation;
        fp::contacts::sceneryContacts(after,before,scene,scene,hit,node,node,100,2000,&trial);
        // The measured first substep is the only outside-to-inside crossing.
        assert(trial.count==1&&!fp::contacts::takeSceneryContact(2000,observation));
        steel.b=tip.position;
        scenery_strike::TrialContacts sustained;
        fp::contacts::sceneryContacts(after,before,scene,scene,hit,node,node,100,2000,&sustained);
        assert(!sustained.count);
        fp::contacts::commitSceneryContacts(trial);
        assert(fp::contacts::takeSceneryContact(2001,observation));
        assert(observation.actor==snapshot.owner&&observation.collider==snapshot.collider&&observation.row==0);
        fp::contacts::commitSceneryContacts(trial);
        assert(!fp::contacts::takeSceneryContact(2001,observation));
        steel.b={9.97f,0,0};scene.minimum.x=9.5f;
        fp::contacts::sceneryContacts(after,before,scene,scene,hit,node,node,100,2020,&sustained);
        assert(!sustained.count);scene.minimum.x=8;
    }
    puts("PASS: a real blade sweep through a regional native BSP resolves once from private poses at 72/90/120 Hz; pressure and uncertified regions are refused");
}
static void testPhysicalDoorContact(){
    testDoorProbe();
    testRegionalDoorCrossing();
    using namespace contact_constraints;
    auto shape=std::make_shared<contact_shape_snapshot::Snapshot>();
    shape->owner=400;shape->shape=300;shape->collider=200;shape->sceneryRow=3;
    shape->minimum={-2,-50,-50};shape->maximum={2,50,50};
    float root[16]{};
    for(unsigned i=0;i<4;++i){root[i*5]=1;shape->world[i*5]=1;}
    shape->world[12]=1000;
    auto surface=std::make_shared<contact_scene::Surface>();
    surface->id=200;surface->solidTree=shape;
    contact_scene::Scene scene;scene.complete=true;scene.surfaces.push_back(surface);
    contact_round_snapshot::Snapshot round;round.collider=200;round.owner=400;round.shape=300;round.sceneryRow=3;
    round.type=1;round.center={1000,0,0};round.axes[0]={2,0,0};round.axes[1]={0,50,0};round.axes[2]={0,0,50};
    auto ellipse=std::make_shared<contact_scene::Surface>();
    assert(contact_scene::round(round,{},100,*ellipse));
    for(auto candidate:{surface,ellipse})for(unsigned hz:{72u,90u,120u})for(unsigned test=0;test<16;++test){
        scene.surfaces[0]=candidate;contact_scene::Scene previous=scene;
        auto old=std::make_shared<contact_scene::Surface>(*candidate);
        if(candidate->solidTree)old->solidTree=std::make_shared<contact_shape_snapshot::Snapshot>(*shape);
        previous.surfaces[0]=old;
        contact_runtime::Frame before{},current{};
        before.epoch=current.epoch=3;before.holder=current.holder=1;
        before.playerBlade=current.playerBlade=true;
        before.time=1000000000;current.time=before.time+1000000000/hz;
        auto &hand=before.hand[1];hand.weapons=1;hand.item=current.hand[1].item=123;
        auto &piece=hand.weapon[0];piece.radius=.006f;piece.a={9.f,0,0};piece.b={9.8f,0,0};
        Result response{};auto &h=response.bladeWorld[0];response.bladeWorldCount=1;
        h={200,{10,0,0},{-1,0,0},3,true,3};
        float moved[16];memcpy(moved,root,sizeof moved);
        switch(test){
            case 1:h.speed=1.79f;break;
            case 2:h.inwardWorldSpeed=0;break;
            case 3:moved[12]=300.f/hz;break; // player carries sword onto target
            case 4:piece.b.x=10;break;        // already held through the solid
            case 5:piece.gripHardware=true;break;
            case 6:h.known=false;break;
            case 7:current.hand[1].item=441;break;
            case 8:before.time=current.time-101000000;break;
            case 9:before.epoch=1;break;
        }
        fp::contacts::sceneryLedger={};fp::contacts::sceneryPending=false;
        if(test==10){shape->owner=0;ellipse->roundOwner=0;}
        if(test==13){if(old->solidTree)old->solidTree->sceneryRow=0;else old->roundRow=0;}
        if(test==14){shape->sceneryRow=-1;ellipse->roundRow=-1;}
        if(test==15){if(old->solidTree)old->solidTree->shape=501;else old->roundShape=501;}
        if(test==12)current.playerBlade=false;
        fp::contacts::sceneryContacts(current,before,scene,previous,response,root,moved,100,2000);
        scenery_strike::Hit delivered{};
        const auto when=test==11?2101:2020;
        const bool admitted=fp::contacts::takeSceneryContact(when,delivered);
        assert(admitted==(test==0));
        if(admitted){
            assert(delivered.actor==400&&delivered.collider==200&&delivered.shape==300&&delivered.row==3&&delivered.point[0]==10);
            fp::contacts::sceneryContacts(current,before,scene,previous,response,root,moved,100,2021);
            assert(!fp::contacts::takeSceneryContact(2022,delivered));
        }
        shape->owner=400;ellipse->roundOwner=400;shape->sceneryRow=3;ellipse->roundRow=3;
    }
    puts("PASS: solid and round native shape cuts, authored row and receiver continuity, pressure, drag, locomotion, adjacent objects and one cut per gesture at 72/90/120 Hz");
}
