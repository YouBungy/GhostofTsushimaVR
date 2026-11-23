#include "../mod/src/contact_geometry.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_geometry;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
struct Scene{contact_constraints::Kind kind=contact_constraints::Kind::World;bool hands=true,weapons=true;};
static bool query(void *p,const Sweep *s,unsigned count,Hit *out){
    const auto &scene=*(Scene*)p;
    for(unsigned i=0;i<count;++i){out[i]={};if(!accepts(s[i].part,scene.kind,scene.hands,scene.weapons))continue;
        Touch a,b;const auto sa=triangle(s[i].from,s[i].to,s[i].radius,{0,-2,-2},{0,2,-2},{0,2,2},a);
        const auto sb=triangle(s[i].from,s[i].to,s[i].radius,{0,-2,-2},{0,2,2},{0,-2,2},b);
        if(sa==Status::Invalid||sb==Status::Invalid)return false;
        if(sa!=Status::Hit&&sb!=Status::Hit)continue;
        const auto h=sa==Status::Hit&&(sb!=Status::Hit||a.fraction<=b.fraction)?a:b;
        out[i]={true,h.fraction,h.point,h.normal,{},42,scene.kind};
    }return true;
}
static float run(float speed,Part part,Kind kind,bool hands=true,bool weapons=true){
    State state;contact_feedback::BatchGate feedback;Scene scene{kind,hands,weapons};
    Point point{{-.052f,0,0},.05f,part};Frame frame{1,1000000000,hands,weapons,true,&point,1};
    auto r=state.step(frame,query,&scene);feedback.step(1000,1,true,r.valid,r.contacts,r.count);
    frame.sample+=20000000;r=state.step(frame,query,&scene);feedback.step(1020,1,true,r.valid,r.contacts,r.count);
    point.position.x+=speed*.02f;frame.sample+=20000000;r=state.step(frame,query,&scene);
    const auto pulse=feedback.step(1040,1,hands||weapons,r.valid,r.contacts,r.count);
    const bool expected=accepts(part,kind,hands,weapons);
    check(r.valid&&r.constrained==expected,"accepted collision becomes a constrained target");
    if(expected)check(point.position.x+r.translation.x<=-.0509f,"hand surface stays outside wall");
    for(unsigned i=0;i<10;++i){frame.sample+=20000000;point.position.x+=.002f;r=state.step(frame,query,&scene);
        check(feedback.step(1060+i*20,1,true,r.valid,r.contacts,r.count).amplitude==0,"pressing into held contact stays quiet");}
    // A load/recenter invalidates contact history and never generates an impact.
    ++frame.epoch;frame.sample+=20000000;r=state.step(frame,query,&scene);
    check(feedback.step(1260,frame.epoch,true,r.valid,r.contacts,r.count).amplitude==0,"epoch is not an impact");
    return pulse.amplitude;
}
int main(){
    const float soft=run(.2f,Part::Hand,Kind::World),hard=run(2.f,Part::Hand,Kind::World);
    check(soft>0&&hard>soft,"actual constrained impact scales with approach speed");
    check(run(1.f,Part::Weapon,Kind::World)>0,"weapon hits world");
    check(run(1.f,Part::Weapon,Kind::Player)>0,"weapon hits player body");
    check(run(1.f,Part::Weapon,Kind::Living)==0,"weapon passes other living actors without contact rumble");
    check(run(1.f,Part::Hand,Kind::Living)>0,"hand touches living actors");
    check(run(1.f,Part::Weapon,Kind::World,false,true)>0,"weapon collision works with hand collision disabled");
    std::puts("contact pipeline: volume hit -> target constraint -> proportional pulse, hold silence, living filter and epoch PASS");
}
