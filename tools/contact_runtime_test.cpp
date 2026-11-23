#include "../mod/src/contact_runtime.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_runtime;
static void check(bool b,const char *s){if(!b){std::fprintf(stderr,"FAIL: %s\n",s);std::exit(1);}}
static std::shared_ptr<Scene> scene(uint64_t time,Kind kind=Kind::World){
    auto s=std::make_shared<Scene>();s->epoch=1;s->time=time;s->complete=true;s->minimum={-4,-4,-4};s->maximum={4,4,4};
    auto wall=std::make_shared<contact_scene::Surface>();wall->id=9;wall->kind=kind;
    const contact_scene::Triangle triangles[]={{{0,-3,-3},{0,3,-3},{0,3,3}},{{0,-3,-3},{0,3,3},{0,-3,3}}};
    check(wall->mesh.build(triangles,2),"wall fixture");s->surfaces.push_back(wall);return s;
}
static Frame frame(uint64_t tick){
    Frame f;f.epoch=1;f.tick=tick;f.time=1000000000ull+tick*20000000;f.hands=true;f.weapons=true;
    for(auto &h:f.hand){h.valid=true;h.palm=h.wrist={-.2f,0,0};}
    return f;
}
int main(){
    Group g;check(g.capsule({{0,0,0},{0,0,1},.025f}),"blade fits bounded group");
    for(unsigned i=0;i<1001;++i){const V p{.025f,0,float(i)/1000};bool covered=false;
        for(unsigned j=0;j<g.count;++j)covered|=length(sub(p,g.points[j].position))<=g.points[j].radius+1e-6f;
        check(covered,"continuous blade skin is covered between samples");}
    check(!g.capsule({{0,0,0},{0,0,3},.001f}),"over-budget shape refused, never silently truncated");
    Resolver r;auto f=frame(1);f.support=true;f.hand[1].item=10;f.hand[1].weapons=1;
    f.hand[1].weapon[0]={{-.2f,0,0},{-.2f,0,.6f},.03f};
    auto out=r.step(f,scene(f.time));check(out.valid[0]&&out.valid[1],"prime complete two-hand group");
    f.tick++;f.time+=20000000;f.hand[0].palm.x=f.hand[0].wrist.x=-.02f;
    // Support palm alone hits the wall; it must move the entire held group.
    out=r.step(f,scene(f.time));check(out.valid[0]&&out.valid[1]&&out.translation[0].x<-.025f,"support contact constrains holder too");
    check(out.translation[0].x==out.translation[1].x,"hilt relationship stays exact");
    check(out.contact[1].count==1,"holder receives accepted support contact");
    auto repeat=r.step(f,scene(f.time));check(repeat.repeated&&repeat.translation[1].x==out.translation[1].x,"second eye reuses same body solve");
    auto lost=f;lost.hand[0].valid=false;
    check(!r.step(lost,scene(lost.time)).valid[1],"tracking loss cannot reuse a joined grip even within one tick");
    f.support=false;f.tick++;f.time+=20000000;f.hand[0].palm.x=f.hand[0].wrist.x=-.2f;
    out=r.step(f,scene(f.time));check(out.valid[0]&&out.valid[1]&&out.translation[1].x==0,"support release ends shared group");
    f.hand[1].item=11;f.tick++;f.time+=20000000;out=r.step(f,scene(f.time));
    check(out.valid[1]&&!out.contact[1].count,"same-sized new weapon does not inherit contact episode");
    check(!r.step(f,{}).valid[1],"missing scene cannot keep a stale correction");
    auto old=scene(f.time-100000001);check(!r.step(f,old).valid[1],"stale acquisition is refused");
    auto future=scene(f.time+1);check(!r.step(f,future).valid[1],"prediction clock cannot masquerade as acquisition clock");
    f=frame(1);f.hands=false;f.hand[1].item=10;f.hand[1].weapons=1;
    f.hand[1].weapon[0]={{-.1f,0,0},{-.1f,0,.6f},.03f};r.reset();
    check(r.step(f,scene(f.time,Kind::Living)).valid[1],"weapon-only group primes");
    f.tick++;f.time+=20000000;f.hand[1].weapon[0].a.x=f.hand[1].weapon[0].b.x=.05f;
    out=r.step(f,scene(f.time,Kind::Living));check(out.valid[1]&&out.translation[1].x==0&&!out.contact[1].count,"living target never constrains weapon or creates impact");
    r.reset();f=frame(1);f.hand[1].item=10;f.hand[1].weapons=1;
    f.hand[1].weapon[0]={{-.2f,0,0},{-.2f,0,.6f},.03f};
    check(r.step(f,scene(f.time,Kind::ActorAttachment)).valid[1],"enemy-weapon exclusion primes hands and weapon together");
    ++f.tick;f.time+=20000000;
    for(auto &hand:f.hand)hand.palm.x=hand.wrist.x=.05f;
    f.hand[1].weapon[0].a.x=f.hand[1].weapon[0].b.x=.05f;
    out=r.step(f,scene(f.time,Kind::ActorAttachment));
    for(unsigned side=0;side<2;++side)
        check(out.valid[side]&&length(out.translation[side])==0&&!out.contact[side].count,"enemy weapon creates neither physical block nor new collision rumble");
    r.reset();f=frame(1);f.support=true;f.holder=0;
    f.hand[0].item=100;f.hand[0].weapons=1; // bow held in LEFT hand
    f.hand[0].weapon[0]={{-.2f,0,-.6f},{-.2f,0,.6f},.04f};
    f.hand[1].item=101;f.hand[1].weapons=1; // explicitly nocked arrow, not just the right palm
    f.hand[1].weapon[0]={{-.2f,.05f,0},{-.2f,.95f,0},.02f};
    Group bowGroup;check(bowGroup.append(f.hand[0],true,true)&&bowGroup.append(f.hand[1],true,true)&&bowGroup.count>32,
        "complete bow-arrow group fits bounded budget without truncation");
    out=r.step(f,scene(f.time));check(out.valid[0]&&out.valid[1],"left-held bow and attached arrow prime");
    ++f.tick;f.time+=20000000;f.hand[1].weapon[0].a.x=f.hand[1].weapon[0].b.x=.01f;
    out=r.step(f,scene(f.time));
    check(out.valid[0]&&out.valid[1]&&out.translation[0].x<-.025f&&out.translation[0].x==out.translation[1].x,
        "arrow contact moves bow and both hands as one connected group");
    check(out.contact[0].count==1&&out.contact[1].count==1,"connected contact reaches both holders");
    f.support=false;++f.tick;f.time+=20000000;
    f.hand[1].weapon[0].a.x=f.hand[1].weapon[0].b.x=-.2f;
    out=r.step(f,scene(f.time));check(out.valid[0]&&out.valid[1]&&length(out.translation[0])==0,
        "unnocking releases group and resets constraint episode");
    f.support=true;f.holder=2;++f.tick;f.time+=20000000;
    check(!r.step(f,scene(f.time)).valid[0],"invalid holder is refused");
    Exchange exchange;auto s=scene(1000000000);
    check(exchange.publish(1,s->time,s)&&exchange.read(1,s->time)==s,"publish owned completed scene");
    check(!exchange.publish(1,s->time-1,scene(s->time-1))&&exchange.read(1,s->time)==s,"late worker result cannot rewind geometry");
    check(!exchange.publish(1,s->time+1,{})&&!exchange.read(1,s->time+1),"failed acquisition removes prior scene");
    auto newer=scene(s->time+2);newer->epoch=2;check(exchange.publish(2,newer->time,newer),"new load generation publishes");
    check(!exchange.publish(1,newer->time+1,scene(newer->time+1))&&exchange.read(2,newer->time)==newer,"late old-load worker cannot replace the new world");
    check(s->surfaces.size()==1,"old readers retain their owned scene after invalidation");
    std::puts("contact runtime: owned publication, capsule coverage, two-hand coherence, epochs, clocks and living exclusion PASS");
}
