#include <array>
#include "../mod/src/contact_cache.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_capture;
static void check(bool b,const char *message){if(!b){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
struct Memory {
    std::vector<unsigned char> data=std::vector<unsigned char>(2*1024*1024);
    std::vector<uintptr_t> candidates;bool inside=false,failClass=false,changeOwner=false,changeClass=false,loseClass=false,enemyGear=false;unsigned reads=0,ownerReads=0,classReads=0;
    template<class T>void put(uintptr_t p,T v){std::memcpy(data.data()+p-0x10000,&v,sizeof v);}
    static bool read(void *p,uintptr_t a,void *out,size_t n){auto &m=*(Memory*)p;
        check(m.inside,"engine data read outside candidate callback");++m.reads;
        if(a<0x10000||a-0x10000>m.data.size()||n>m.data.size()-(a-0x10000))return false;
        std::memcpy(out,m.data.data()+a-0x10000,n);
        if(m.changeHeight&&a==0x20000&&++m.heightReads>1)static_cast<unsigned char*>(out)[0]^=1;
        if(m.changeOwner&&a==0x10510&&++m.ownerReads>1)*static_cast<uintptr_t*>(out)+=16;
        return true;
    }
    uintptr_t unknownOwner=0;
    bool changeHeight=false;
    unsigned heightReads=0;
    static bool classify(void *p,uintptr_t owner,Kind &kind){auto &m=*(Memory*)p;check(m.inside,"classification outside callback");++m.classReads;kind=m.enemyGear?Kind::ActorAttachment:m.changeClass&&m.classReads>1?Kind::Living:Kind::World;return (!m.unknownOwner||owner!=m.unknownOwner)&&!m.failClass&&!(m.loseClass&&m.classReads>1);}
    static int query(void *p,unsigned flags,unsigned count,const segment_query::Ray*,const segment_query::Filter *filter,segment_query::NativeHit**,unsigned,segment_query::NativeHit*){
        auto &m=*(Memory*)p;check(flags==0&&count==1,"native adapter bounds query contract");
        for(auto id:m.candidates){m.inside=true;const bool accepted=filter->accepts(filter->context,(void*)id);m.inside=false;check(!accepted,"enumeration must never invoke native narrowphase");}return 0;
    }
};
static void sphere(Memory &m){
    m.candidates={0x10000,0x10000};m.put(0x10000,uintptr_t(0x10100));m.put(0x10018,uintptr_t(0x10300));
    m.put(0x10010,uintptr_t(0x10500));m.put(0x10510,uintptr_t(0x10600));
    m.put(0x101a4,1u<<28);m.put(0x10168,8u);m.put(0x10100,V{0,0,0});m.put(0x1010c,20.f);
    for(unsigned i=0;i<4;++i)m.put(0x10300+i*20,1.f);
    m.put(0x10330,V{10000,20000,30000});
}
static Batch batch(Memory &m){Batch b;b.source={Memory::read,&m,Memory::classify,&m,0,{},8};
    b.originNative={10000,20000,30000};b.minimumNative={9900,19900,29900};b.maximumNative={10100,20100,30100};return b;}

static void checkNativeMaterialParts(){
    using M=contact_material::Kind;
    Memory m;sphere(m);
    m.put(0x101a4,0u);m.put(0x101a0,int16_t(-1));m.put(0x10116,uint16_t(6));
    m.put(0x10130,uintptr_t(0x10900));m.put(0x10138,uintptr_t(0x10700));m.put(0x10140,uintptr_t(0x10800));
    m.put(0x10148,int16_t(0));m.put(0x1014a,int16_t(6));
    m.put(0x10150,V{-20,-30,-40});m.put(0x1015c,V{20,30,40});
    // Deliberately permute the BSP nodes relative to the source part table.
    const unsigned order[6]={3,0,5,2,1,4};const int8_t materials[6]={7,3,9,21,6,26};
    const V normals[6]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    const float extents[6]={20,20,30,30,40,40};
    const M expected[6]={M::Wood,M::Metal,M::Ground,M::None,M::None,M::Generic};
    for(unsigned i=0;i<6;++i){
        m.put(0x10700+6*i,contact_bsp::Node{uint16_t(order[i]),int16_t(i<5?i+1:-1),-1});
        m.put(0x10800+16*i,contact_bsp::Plane{normals[i],extents[i]});
        m.put(0x10900+6*i+5,materials[i]);
    }
    auto acquired=batch(m);segment_query::Scratch tmp;
    check(acquired.acquire(Memory::query,&m,tmp)==contact_capture::Status::Ok,"native mixed scene acquired");
    check(acquired.materialBytes==36 && acquired.shapes[0].solid.planeMaterials.size()==6,"bounded six-byte records read once");
    auto built=acquired.prepare(7,1000000000);check(built&&built->surfaces.size()==1,"native material survived callback");
    built->motion[0]=contact_motion::Sample::stationary();
    const V origin=built->origin;
    const auto checkFace=[&](unsigned side,M wanted){
        QueryContext ctx{built.get(),7,1000000000,true,true};
        for(Part part:{Part::Hand,Part::Weapon}){
            const auto n=normals[side];const V at=add(origin,mul(n,extents[side]*.01f));
            Sweep path{add(at,mul(n,.12f)),sub(at,mul(n,.12f)),.012f,part};
            Hit hit;check(query(&ctx,&path,1,&hit)&&hit.touching,"actual material contact in acquired scene");
            check(hit.sound==wanted,"accepted native BSP plane owns the sound");
            check(length(sub(hit.point,at))<.0001f,"sound contact point stays in game world metres");
            // Follow the selected feature through the real solver's per-surface
            // winner and the haptic episode into the spatial sound event.
            contact_constraints::State solver;contact_feedback::BatchGate gate;
            Point point{path.from,path.radius,part};
            contact_constraints::Frame f{7,1000000000,true,true,true,&point,1};
            auto outcome=solver.step(f,query,&ctx);check(outcome.valid&&!outcome.count,"clear physical onset");
            gate.stepAt(f.sample,7,true,true,nullptr,0);
            point.position=sub(at,mul(n,.003f));f.sample+=11000000;ctx.time=f.sample;
            outcome=solver.step(f,query,&ctx);
            check(outcome.valid&&outcome.count==1,"one confirmed physical episode");
            contact_feedback::ImpactSound onset{};
            const auto rumble=gate.stepAt(f.sample,7,true,outcome.valid,outcome.contacts,outcome.count,1,&onset);
            check(rumble.amplitude>0 && (wanted==M::None?!onset.surface:
                onset.material==wanted&&onset.hand==(part==Part::Hand)&&length(sub(onset.position,at))<.0001f),
                "struck native surface, source position and hand reach the sound event");
            ctx.time=1000000000;
            if(part==Part::Weapon){
                Point panel{{},.033f,part};panel.skin=.003f;
                panel.along=side<2?V{0,.022f,0}:V{.022f,0,0};
                panel.across=side>=4?V{0,.012f,0}:V{0,0,.012f};
                path.radius=panel.radius;path.patch=path.oldPatch=&panel;
                check(query(&ctx,&path,1,&hit)&&hit.touching&&hit.sound==wanted&&
                    std::fabs(dot(n,sub(hit.point,at)))<.0001f,"finite blade panel reports its physical face");
            }
        }
    };
    for(unsigned i=0;i<6;++i)checkFace(i,expected[i]);
    const auto atCorner=add(origin,{.2f,.3f,0});
    QueryContext corner{built.get(),7,1000000000,true,true};
    Sweep towardEdge{add(atCorner,{.04f,.04f,0}),sub(atCorner,{.01f,.01f,0}),.012f,Part::Hand};
    Hit edge;check(query(&corner,&towardEdge,1,&edge)&&edge.touching&&edge.sound==M::Generic,
        "a simultaneous strike on the wood/dirt edge keeps generic audio");
    contact_cache::Cache cache;
    auto original=cache.prepare(acquired,11,1000000000);
    auto repeat=cache.prepare(acquired,11,1010000000);
    check(original&&repeat&&original->surfaces[0]==repeat->surfaces[0],"cache reuses identical part materials");
    auto changed=acquired;changed.shapes[0].solid.planeMaterials[0]=3;
    auto replaced=cache.prepare(changed,11,1020000000);
    check(replaced&&replaced->surfaces[0]!=original->surfaces[0]&&
        replaced->surfaces[0]->solidTree->planeMaterials[0]==3&&original->surfaces[0]->solidTree->planeMaterials[0]==7,
        "replaced native part audible on next snapshot, earlier readers stay intact");
    auto fallback=std::make_shared<Surface>(*built->surfaces[0]);
    fallback->traceSolid=true;fallback->traceBounds={{-.2f,-.3f,-.4f},{.2f,.3f,.4f}};
    built->surfaces[0]=fallback;for(unsigned i=0;i<6;++i)checkFace(i,expected[i]);
    m.put(0x10130,uintptr_t(0x443000));
    check(acquired.acquire(Memory::query,&m,tmp)==contact_capture::Status::Ok &&
        acquired.shapes.size()==1 && acquired.shapes[0].solid.planeMaterials.empty(),
        "unreadable optional metadata leaves the geometry intact");
    built=acquired.prepare(7,1000000000);built->motion[0]=contact_motion::Sample::stationary();checkFace(1,M::Generic);
    m.put(0x101a0,int16_t(7));
    check(acquired.acquire(Memory::query,&m,tmp)==contact_capture::Status::Ok&&acquired.materialBytes==0,
        "a uniform shape never reads per-part metadata");
    built=acquired.prepare(7,1000000000);built->motion[0]=contact_motion::Sample::stationary();checkFace(1,M::Wood);
    std::puts("Mixed native BSP audio: six permuted materials, hand and blade, BVH/BSP, contact position, quiet water, edges, cache and missing data PASS");
}
static void checkTerrainTileBorders(){
    constexpr uintptr_t manager=0x10000,tiles=0x11000,buckets=0x12000,entry=0x12100,resources=0x13000;
    constexpr uintptr_t land=0x18000,shape=0x18100,xform=0x18300,prop=0x19000,propShape=0x19100,propTransform=0x19300;
    const contact_terrain_snapshot::Layout layout{0x14000,0x15000,0x16000};
    constexpr uint64_t time=1000000000;
    unsigned runs=0,knownGround=0,knownProp=0,unknownRejected=0,emptyRefused=0,observedOverMissing=0,changedRefused=0,brokenRefused=0;
    for(unsigned flip=0;flip<2;flip++)for(float angle:{0.f,.6f,-.73f})for(float tilt:{0.f,.23f}){
        // The same real tile header layout as the archived acquisition fixture. West
        // of the tile boundary no tile is streamed. A separately owned prop has a
        // real native ellipsoid transform and surface ID.
        Memory m;auto b=batch(m);b.source.terrain=manager;b.source.layout=layout;
        m.candidates=flip?std::vector<uintptr_t>{land,prop}:std::vector<uintptr_t>{prop,land};
        m.put(land,shape);m.put(land+0x18,xform);m.put(shape+0xa4,3u<<28);m.put(shape+0x68,8u);
        const float c=std::cos(angle),s=std::sin(angle),ct=std::cos(tilt),st=std::sin(tilt);
        const V origin{10000,20000,30000};
        float mat[16]={c,s,0,0,-s*ct,c*ct,st,0,s*st,-c*st,ct,0,origin.x,origin.y,origin.z,1};
        for(unsigned i=0;i<16;i++)m.put(xform+4*i,mat[i]);
        m.put(manager+0x300,tiles);m.put(manager+0x458,1);m.put(manager+0x424,1u);m.put(manager+0x430,buckets);m.put(manager+0x3f0,resources);
        m.put(buckets,entry);m.put(resources,0);
        m.put(layout.resources+8,uintptr_t(0x17000));m.put(0x17030,uintptr_t(0x20000));
        m.put(prop,propShape);m.put(prop+0x18,propTransform);m.put(propShape+0xa4,1u<<28);
        m.put(propShape+0x68,8u);m.put(propShape+0x0c,7.f);m.put(propShape+0xa0,int16_t(7));
        m.put(propShape,V{0,0,0});for(unsigned i=0;i<4;i++)m.put(propTransform+i*20,1.f);
        auto world=[&](V local){return contact_scene::worldPoint(local,mat,{},100);};
        const V propPos=mul(world({75,63,20}),100);m.put(propTransform+0x30,propPos);
        b.originNative=origin;b.minimumNative={1e10f,1e10f,1e10f};b.maximumNative={-1e10f,-1e10f,-1e10f};
        for(unsigned corner=0;corner<8;corner++){
            const V w=mul(world({corner&1?136.f:-51.f,corner&2?120.f:7.f,corner&4?50.f:-50.f}),100);
            b.minimumNative=contact_mesh::min(b.minimumNative,w);b.maximumNative=contact_mesh::max(b.maximumNative,w);
        }
        segment_query::Scratch scratch;
        const auto evaluate=[&](const std::shared_ptr<const Scene> &scene,Part part){
            if(!scene)return;
            auto sweep=[&](V from,V to,bool observed,Hit &hit){
                QueryContext context{scene.get(),7,time,true,true};context.observedSurfacesOnly=observed;
                Sweep path{world(from),world(to),.009f,part};return contact_scene::query(&context,&path,1,&hit);
            };
            Hit hit;
            knownGround+=sweep({65,53,30},{65,53,-18},false,hit)&&hit.touching&&hit.surface==land;
            knownProp+=sweep({106,63,20},{69,63,20},false,hit)&&hit.touching&&hit.surface==prop;
            unknownRejected+=!sweep({-22,60,30},{-22,60,-10},false,hit);
        };
        b.acquire(Memory::query,&m,scratch);contact_cache::Cache cache;
        auto direct=b.prepare(7,time);
        auto cached=cache.prepare(b,7,time);
        for(auto mode:{Part::Hand,Part::Weapon}){evaluate(direct,mode);evaluate(cached,mode);runs+=2;}
        // A missing tile cannot certify a clear sweep, but an independently read
        // object can still confirm an observed hit for the visual solver.
        m.put(resources,-1);b.acquire(Memory::query,&m,scratch);auto scene=cache.prepare(b,7,time);
        if(scene){Hit hit;QueryContext ctx{scene.get(),7,time,true,true};ctx.observedSurfacesOnly=true;
            Sweep path{world({106,63,20}),world({69,63,20}),.009f,Part::Hand};
            observedOverMissing+=contact_scene::query(&ctx,&path,1,&hit)&&hit.touching&&hit.surface==prop;}
        m.candidates={land};emptyRefused+=b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Unavailable&&!b.prepare(7,time);
        // A failed native read or a changed height invalidates the entire acquisition.
        m.candidates={prop,land};m.put(resources,0);m.put(0x17030,uintptr_t(0x900000));
        brokenRefused+=b.acquire(Memory::query,&m,scratch)!=contact_capture::Status::Ok&&!b.prepare(7,time);
        m.put(0x17030,uintptr_t(0x20000));m.changeHeight=true;
        changedRefused+=b.acquire(Memory::query,&m,scratch)!=contact_capture::Status::Ok&&!b.prepare(7,time);
    }
    std::printf("paths %u; known ground %u; nearby prop %u; unknown tile refused %u; bare unknown refused %u/12; positive prop in otherwise missing terrain %u/12; unreadable refused %u/12; changed refused %u/12\n",runs,knownGround,knownProp,unknownRejected,emptyRefused,observedOverMissing,brokenRefused,changedRefused);
    check(knownGround==runs && knownProp==runs, "loaded terrain and scenery survive a missing adjacent tile");
    check(unknownRejected==runs && observedOverMissing==12, "accept only observed contact in missing terrain");
    check(emptyRefused==12 && changedRefused==12 && brokenRefused==12, "unreadable and changed terrain stays unavailable");
}


// An unrelated actor or trigger must not erase scenery already recorded for
// either controller. Retain the cap for the first genuinely additional solid.
static void checkCrowdedScenery() {
    Memory m; sphere(m);
    auto b=batch(m); segment_query::Scratch scratch;
    const uintptr_t filteredShape=0x80000;
    m.put(filteredShape+0x68,4u);
    std::vector<uintptr_t> solid, filtered;
    for (unsigned i=0;i<=Batch::maxShapes;++i) {
        const uintptr_t p=0x30000+0x40*i;
        m.put(p,uintptr_t(0x10100)); m.put(p+0x18,uintptr_t(0x10300));
        solid.push_back(p);
    }
    for (unsigned i=0;i<310;++i) {
        const uintptr_t p=0x40000+0x40*i;
        m.put(p,filteredShape);
        filtered.push_back(p);
    }
    for (bool solidFirst : {true,false}) {
        m.candidates=solidFirst?std::vector<uintptr_t>{}:filtered;
        m.candidates.insert(m.candidates.end(),solid.begin(),solid.end()-1);
        if(solidFirst)m.candidates.insert(m.candidates.end(),filtered.begin(),filtered.end());
        m.candidates.push_back(solid.front());
        check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&
              b.complete&&b.shapes.size()==Batch::maxShapes,
              "filtered scenery candidates cannot evict 128 eligible solids in either order");
        m.candidates.push_back(solid.back());
        check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Capacity&&!b.complete,
              "129 genuinely eligible solids must still fail closed");
    }
    // Fill with known solids, then encounter an excluded actor on the primary mask.
    m.candidates.assign(solid.begin(),solid.end()-1);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok,"known scenery loaded");
    m.enemyGear=true; m.inside=true; b.collect(solid.back()); m.inside=false;
    check(b.status==contact_capture::Status::Ok&&b.shapes.size()==Batch::maxShapes&&b.ignored==1,
          "excluded enemy attachment after the final wall keeps the wall");
}

int main(){
    checkCrowdedScenery();
    checkTerrainTileBorders();
    checkNativeMaterialParts();
    Memory m;sphere(m);Batch b=batch(m);segment_query::Scratch scratch;
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.complete&&b.shapes.size()==1&&b.seenCount==1,"duplicate candidate copied once");
    const unsigned reads=m.reads;std::fill(m.data.begin(),m.data.end(),0); // engine memory gone
    auto scene=b.prepare(1,1000000000);check(scene&&m.reads==reads,"preparation survives engine memory retirement");
    QueryContext q{scene.get(),1,1000000000,true,false};Sweep sweep{{99.5f,200,300},{100.5f,200,300},.05f,Part::Hand};Hit hit;
    check(contact_scene::query(&q,&sweep,1,&hit)&&hit.touching&&std::fabs(hit.fraction-.25f)<1e-4,"owned prepared sphere gives correct world contact");
    // The game's measured scenery shares its touch bit with actors. Only a
    // classified world object may enter through that supplemental bit.
    for (unsigned flags : {0x3bu,0x83bu,0x103bu,0x2u,0x200u,0x4u}) {
        sphere(m);m.put(0x10168,flags);b=batch(m);b.source.worldTouchMask=2;
        check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok,"scenery category acquisition");
        const bool solid=(flags & 0xa)!=0;
        check(b.shapes.size()==unsigned(solid),"wood, stone, trunk and touch-only world; water and grass pass");
        if(solid){
            scene=b.prepare(1,1000000000);q.scene=scene.get();
            check(scene && contact_scene::query(&q,&sweep,1,&hit) && hit.touching,"native touch category yields a physical hit");
        }
    }
    for (bool unknown : {false,true}) {
        sphere(m);m.put(0x10168,2u);b=batch(m);b.source.worldTouchMask=2;m.enemyGear=!unknown;m.failClass=unknown;
        check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok && b.shapes.empty(),
              "touch-only held weapons and unclassified actors never obstruct the hands or blade");
    }
    m.enemyGear=m.failClass=false;
    sphere(m);m.changeOwner=true;m.ownerReads=0;b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Changed&&!b.prepare(1,1),"owner changes cannot create complete scene");m.changeOwner=false;
    m.changeClass=true;m.classReads=0;b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Changed&&!b.complete,"unchanged attachment pointer with changed actor class is refused");m.changeClass=false;
    m.loseClass=true;m.classReads=0;b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Changed&&!b.complete,"retired actor after geometry copy is refused");m.loseClass=false;
    m.failClass=true;b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&!b.prepare(1,1),"only unknown ownership cannot declare clear space");
    m.failClass=false;
    // An unrelated unresolved collider must not remove a measured wall. Its own
    // bounds remain unavailable, and never create an enemy-weapon obstruction.
    m.put(0x11000,uintptr_t(0x10100));m.put(0x11010,uintptr_t(0x11500));m.put(0x11018,uintptr_t(0x11300));
    m.put(0x11510,uintptr_t(0x11600));m.unknownOwner=0x11600;
    for(unsigned i=0;i<4;++i)m.put(0x11300+i*20,1.f);
    m.put(0x11330,V{10070,20000,30000});m.candidates.push_back(0x11000);b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok,"mixed nearby scenery acquired");
    contact_cache::Cache cache;
    const std::shared_ptr<const Scene> scenes[]={b.prepare(2,1000000000),cache.prepare(b,2,1000000000)};
    for(const auto &mixed:scenes){
        check(mixed&&mixed->surfaces.size()==1&&mixed->unavailable.size()==1,"known surface survives an unresolved neighbor");
        QueryContext cq{mixed.get(),2,1000000000,true,false};
        Sweep wall{{99.5f,200,300},{100.1f,200,300},.05f,Part::Hand};
        check(contact_scene::query(&cq,&wall,1,&hit)&&hit.touching,"palm still hits the known surface");
        Sweep unknown{{100.46f,200,300},{100.85f,200,300},.03f,Part::Weapon};
        check(!contact_scene::query(&cq,&unknown,1,&hit),"unknown owner's volume is never a clear path or a weapon block");
    }
    m.unknownOwner=0;sphere(m);
    m.put(0x101a4,7u<<28);b=batch(m);check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Unsupported&&!b.complete,"unsupported solid invalidates whole coverage");
    m.enemyGear=true;b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.complete&&b.ignored==1&&b.shapes.empty(),"enemy weapon excluded before unsupported geometry can block the scene");m.enemyGear=false;
    m.put(0x10168,4u);b=batch(m);check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.ignored==1&&b.shapes.empty(),"native filter excludes non-solid without guessing geometry");
    sphere(m);m.candidates.push_back(0x10800);m.put(0x10800,uintptr_t(0x10900));m.put(0x10818,uintptr_t(0x10300));
    m.put(0x10968,8u);m.put(0x10938,uintptr_t(0x10b00));m.put(0x10940,uintptr_t(0x10c00));
    m.put<int16_t>(0x10948,0);m.put<int16_t>(0x1094a,6);m.put<uint16_t>(0x10916,6);
    m.put(0x10950,V{-10,-10,-10});m.put(0x1095c,V{10,10,10});
    const V normals[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    for(unsigned i=0;i<6;++i){m.put(0x10b00+i*6,contact_bsp::Node{uint16_t(i),int16_t(i==5?-1:i+1),-1});m.put(0x10c00+i*16,contact_bsp::Plane{normals[i],10});}
    b=batch(m);check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.shapes.size()==2,"mixed round/BSP batch acquired");
    check(bool(b.prepare(1,1000000000)),"mixed owned BSP and round scene prepared");
    b.bytes=Batch::maxBytes;unsigned char unused=0;const unsigned before=m.reads;
    check(!b.read(0x10000,&unused,1)&&b.status==contact_capture::Status::Capacity&&m.reads==before,"byte budget rejects before engine read");
    // Loaded terrain, with a large translated world. Its heights retire before BVH construction.
    m=Memory{};m.candidates={0x18000};m.put(0x18000,uintptr_t(0x18100));m.put(0x18018,uintptr_t(0x18300));m.put(0x181a4,3u<<28);m.put(0x18168,8u);
    for(unsigned i=0;i<4;++i)m.put(0x18300+i*20,1.f);m.put(0x18330,V{10000,20000,30000});
    constexpr uintptr_t manager=0x10000,tiles=0x11000,buckets=0x12000,entry=0x12100,resources=0x13000;
    const contact_terrain_snapshot::Layout layout{0x14000,0x15000,0x16000};
    m.put(manager+0x300,tiles);m.put(manager+0x458,1);m.put(manager+0x424,1u);m.put(manager+0x430,buckets);m.put(manager+0x3f0,resources);
    m.put(buckets,entry);m.put(resources,0); // zero-filled entry = loaded LOD0 tile 0,0
    m.put(layout.resources+8,uintptr_t(0x17000));m.put(0x17030,uintptr_t(0x20000));
    b=batch(m);b.minimumNative={10001,20001,29950};b.maximumNative={10070,20070,30050};b.source.terrain=manager;b.source.layout=layout;
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.shapes[0].terrain.size()==8,"terrain coverage inverse-transform and both triangle halves");
    check(m.reads<100,"terrain shares tile and vertex reads between adjacent triangles");
    m.changeHeight=true;
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Changed&&!b.prepare(1,1),
          "a changed first vertex invalidates the whole copied patch");
    m.changeHeight=false;
    m.put(resources,-1);check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Unavailable&&!b.prepare(1,1),"unloaded terrain is not empty space");m.put(resources,0);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok,"valid terrain recovers after missing resource");
    std::fill(m.data.begin(),m.data.end(),0);scene=b.prepare(1,1000000000);check(bool(scene),"owned terrain preparation after resource unload");
    q.scene=scene.get();sweep={{100.3f,200.3f,300.4f},{100.3f,200.3f,299.6f},.03f,Part::Hand};
    check(contact_scene::query(&q,&sweep,1,&hit)&&hit.touching&&std::fabs(hit.fraction-.4625f)<.0001,"terrain swept hand contact retains world position");
    std::puts("contact acquisition: callback lifetime, retirement, ownership changes, complete coverage, native filtering and terrain PASS");
}
