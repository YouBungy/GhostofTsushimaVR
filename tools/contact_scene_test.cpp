#include "../mod/src/contact_scene.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace contact_scene;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static contact_shape_snapshot::Snapshot cube(){
    contact_shape_snapshot::Snapshot s;s.collider=123;s.root=0;s.minimum={-100,-100,-100};s.maximum={100,100,100};
    s.nodes={{0,1,-1},{1,2,-1},{2,3,-1},{3,4,-1},{4,5,-1},{5,-1,-1}};
    s.planes={{{1,0,0},100},{{-1,0,0},100},{{0,1,0},100},{{0,-1,0},100},{{0,0,1},100},{{0,0,-1},100}};
    for(unsigned i=0;i<4;++i)s.world[i*5]=1;return s;
}
static float approach(Scene &scene,V from,V to,float speed,float radius,Part part){
    contact_constraints::State state;contact_feedback::BatchGate gate;
    Point point{from,radius,part};Frame frame{scene.epoch,1000000000,true,true,true,&point,1};
    QueryContext context{&scene,scene.epoch,frame.sample,true,true};
    auto r=state.step(frame,query,&context);gate.step(1000,frame.epoch,true,r.valid,r.contacts,r.count);
    frame.sample+=20000000;context.time=scene.time=frame.sample;
    r=state.step(frame,query,&context);gate.step(1020,frame.epoch,true,r.valid,r.contacts,r.count);
    check(r.valid,"second free sample primes full scene");
    V direction;check(normal(sub(to,from),direction),"nonzero test sweep");
    const float distance=length(sub(to,from));const unsigned steps=unsigned(std::ceil(distance/(speed*.02f)));
    for(unsigned i=1;i<=steps;++i){
        frame.sample+=20000000;context.time=scene.time=frame.sample;
        point.position=add(from,mul(direction,std::min(distance,i*speed*.02f)));
        r=state.step(frame,query,&context);check(r.valid,"full scene produces valid constrained sample");
        const auto p=gate.step(frame.sample/1000000,frame.epoch,true,r.valid,r.contacts,r.count);
        if(r.constrained){
            check(r.count>0,"actual contacts accompany constrained target");
            // Continue pushing, which must not restart the impact envelope.
            for(unsigned j=0;j<5;++j){frame.sample+=20000000;context.time=scene.time=frame.sample;
                point.position=add(point.position,mul(direction,.001f));r=state.step(frame,query,&context);
                check(r.valid&&!gate.step(frame.sample/1000000,frame.epoch,true,r.valid,r.contacts,r.count).milliseconds,"resting/pressing contact remains quiet");}
            return p.amplitude;
        }
    }
    return 0;
}
int main(int argc,char **argv){
    Scene scene;scene.epoch=5;scene.time=1000000000;scene.complete=true;scene.minimum={-20,-20,-20};scene.maximum={20,20,20};
    auto surface=std::make_shared<Surface>();auto s=cube();
    s.world[12]=-107883;s.world[13]=-337724;s.world[14]=5099;
    check(solid(s,{-107883,-337724,5099},100,*surface),"prepare native solid into owned query mesh");scene.surfaces.push_back(surface);
    QueryContext context{&scene,5,1000000000,true,true};Sweep sweep{{-2,0,0},{2,0,0},.05f,Part::Hand};Hit hit;
    check(!query(nullptr,&sweep,1,&hit),"missing scene adapter is refused without dereferencing it");
    check(query(&context,&sweep,1,&hit)&&hit.touching&&std::fabs(hit.fraction-.2375f)<1e-5,"full native transform/units path hits expected face");
    const Sweep inside{{0,0,0},{.1f,0,0},.05f,Part::Hand};
    check(!query(&context,&inside,1,&hit),"acquired inside a BSP solid is not a clear or arbitrary internal-face contact");
    {
        State state;Point p{{-.99f,0,0},.05f,Part::Hand};
        Frame f{scene.epoch,scene.time,true,true,true,&p,1};
        check(!state.step(f,query,&context).valid&&!state.have,"BSP interior is rejected at initial acquisition");
        f.hasSeed=true;f.seedTranslation={-.5f,0,0};
        auto recovered=state.step(f,query,&context);
        check(recovered.valid&&recovered.constrained&&std::fabs(p.position.x+recovered.translation.x+1.051f)<1e-5,"BSP interior recovers through verified outside seed");
        check(recovered.count==1&&contact_feedback::approachSpeed(recovered.contacts[0].velocity,recovered.contacts[0].surfaceVelocity,recovered.contacts[0].normal)==0,"BSP recovery is not an impact");
        Scene empty=scene;empty.surfaces.clear();QueryContext e{&empty,empty.epoch,empty.time,true,true};
        Sweep invalid{{-2,0,0},{2,0,0},.05f,Part::Hand};
        invalid.from.x=std::numeric_limits<float>::quiet_NaN();
        check(!query(&e,&invalid,1,&hit),"empty scene cannot bless a nonfinite sweep");
        invalid.from.x=-2;invalid.radius=-1;
        check(!query(&e,&invalid,1,&hit),"empty scene cannot bless a negative volume");
        invalid.radius=.05f;empty.minimum.x=empty.maximum.x+1;
        check(!query(&e,&invalid,1,&hit),"invalid coverage refused before empty-scene miss");
    }
    const float soft=approach(scene,{-1.06f,0,0},{-.9f,0,0},.2f,.05f,Part::Hand);
    const float hard=approach(scene,{-1.06f,0,0},{-.9f,0,0},2.f,.05f,Part::Hand);
    check(soft>0&&hard>soft,"prepared native scene produces proportional impact rumble");
    surface->kind=Kind::Living;sweep.part=Part::Weapon;context.time=scene.time;
    check(query(&context,&sweep,1,&hit)&&!hit.touching,"weapon skips living owner");
    surface->kind=Kind::ActorAttachment;
    check(query(&context,&sweep,1,&hit)&&!hit.touching,"enemy weapon does not stop player weapon");
    sweep.part=Part::Hand;
    check(query(&context,&sweep,1,&hit)&&!hit.touching,"enemy weapon does not stop player hand");
    sweep.part=Part::Weapon;
    surface->kind=Kind::Player;check(query(&context,&sweep,1,&hit)&&hit.touching,"weapon retains player body");
    surface->kind=Kind::World;surface->velocity={-.5f,0,0};surface->angularVelocity={0,0,2};surface->motionCenter={};
    check(query(&context,&sweep,1,&hit)&&std::fabs(hit.surfaceVelocity.y+2)<1e-5,"impact uses linear and angular surface velocity");
    scene.motion.emplace_back();
    check(query(&context,&sweep,1,&hit)&&hit.touching&&!hit.motionKnown,"unknown surface motion constrains geometry without inventing an impact speed");
    scene.motion[0]=contact_motion::Sample::stationary();
    check(query(&context,&sweep,1,&hit)&&hit.motionKnown&&length(hit.surfaceVelocity)==0,"per-acquisition motion replaces old surface motion");
    scene.motion.clear();
    ++context.epoch;check(!query(&context,&sweep,1,&hit),"old scene epoch refused");--context.epoch;
    context.time+=100000001;check(!query(&context,&sweep,1,&hit),"stale geometry refused");context.time=scene.time;
    scene.complete=false;check(!query(&context,&sweep,1,&hit),"incomplete native query not interpreted as clear");scene.complete=true;
    sweep.to.x=30;check(!query(&context,&sweep,1,&hit),"outside snapshot coverage refused");
    unsigned nativeControls=0;
    if(argc==2){
        FILE *f=std::fopen(argv[1],"rb");check(f!=nullptr,"private controls open");unsigned scenes=0;
        check(std::fread(&scenes,4,1,f)==1&&scenes<128,"private scene count");
        for(unsigned si=0;si<scenes;++si){
            unsigned nn,np,nr;int root;float bounds[6];
            check(std::fread(&nn,4,1,f)==1&&std::fread(&np,4,1,f)==1&&std::fread(&nr,4,1,f)==1&&std::fread(&root,4,1,f)==1&&nn<4096&&np<4096&&nr<4096,"private scene limits");
            check(std::fread(bounds,sizeof bounds,1,f)==1,"bounds");contact_shape_snapshot::Snapshot native;
            native.collider=si+1;native.root=root;native.minimum={bounds[0],bounds[1],bounds[2]};native.maximum={bounds[3],bounds[4],bounds[5]};
            native.nodes.resize(nn);native.planes.resize(np);for(unsigned i=0;i<4;++i)native.world[i*5]=1;
            check(std::fread(native.nodes.data(),sizeof(contact_bsp::Node),nn,f)==nn&&std::fread(native.planes.data(),sizeof(contact_bsp::Plane),np,f)==np,"private geometry");
            auto object=std::make_shared<Surface>();check(solid(native,{},1,*object),"native capture prepares into actual scene");
            Scene actual;actual.epoch=si+1;actual.time=1000000000;actual.complete=true;
            actual.minimum={-1000,-1000,-1000};actual.maximum={1000,1000,1000};actual.surfaces.push_back(object);
            for(unsigned ri=0;ri<nr;++ri){float v[7];check(std::fread(v,sizeof v,1,f)==1,"private ray");
                const V a{v[0],v[1],v[2]},b{v[3],v[4],v[5]};
                QueryContext qc{&actual,actual.epoch,actual.time,true,true};Sweep sw{a,b,.0001f,Part::Weapon};Hit h;
                check(query(&qc,&sw,1,&h)&&h.touching&&std::fabs(h.fraction-v[6])<.006f,"native observed ray -> prepared scene control");
                V dir;check(normal(sub(b,a),dir),"captured ray direction");
                // Approach only the verified surface, with a real hand radius;
                // log endpoints are precision-limited, so derive the crossing
                // point from the native-backed mesh rather than rounded text.
                const V start=sub(h.point,mul(dir,.08f)),end=add(h.point,mul(dir,.01f));
                const float feedback=approach(actual,start,end,1,.01f,Part::Weapon);
                check(feedback>0,"native captured wall -> constraint -> impact feedback");++nativeControls;
            }
        }
        std::fclose(f);
    }
    std::printf("owned contact scene: prepared geometry, impact feedback, living/self filters, stale/coverage refusal PASS; native controls=%u\n",nativeControls);
}
