#include "../mod/src/contact_constraints.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace contact_constraints;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static bool near(float a,float b){return std::fabs(a-b)<.0002f;}
struct Room { bool corner=false,fail=false,malformed=false;unsigned calls=0; };
// Analytic sphere versus x=0 / y=0 walls. This is a mathematical oracle for
// constraints/feedback; it is deliberately NOT presented as native game proof.
static bool walls(void *ctx,const Sweep *s,unsigned n,Hit *out){
    auto &room=*static_cast<Room*>(ctx);++room.calls;if(room.fail)return false;
    for(unsigned i=0;i<n;++i){
        out[i]={};float time=2;int axis=-1;
        for(int a=0;a<(room.corner?2:1);++a){
            const float from=a?s[i].from.y:s[i].from.x,to=a?s[i].to.y:s[i].to.x;
            if(to>=s[i].radius+.0011f)continue;
            const float t=from==to?0:std::clamp((from-s[i].radius)/(from-to),0.f,1.f);
            if(t<time){time=t;axis=a;}
        }
        if(axis<0)continue;
        auto &h=out[i];h.touching=true;h.fraction=time;h.surface=axis+1;
        h.normal=axis?V{0,1,0}:V{1,0,0};h.point={};
        if(room.malformed)h.normal={0,0,0};
    }return true;
}
static Frame frame(uint64_t time,const Point *p,unsigned n=1,uint64_t epoch=1){return {epoch,time,true,true,true,p,n};}
int main(){
    check(accepts(Part::Hand,Kind::Living,true,false),"hands stop at living actors");
    check(!accepts(Part::Weapon,Kind::Living,false,true),"weapons pass through living actors");
    check(accepts(Part::Weapon,Kind::Player,false,true),"weapon stops at own body");
    check(!accepts(Part::Hand,Kind::World,false,true),"hand switch independent");
    check(!accepts(Part::Weapon,Kind::World,true,false),"weapon switch independent");
    V shift{};Plane corner[]={{{1,0,0},.2f},{{0,1,0},.3f},{{1,0,0},.1f}};
    check(project(shift,corner,3)&&near(shift.x,.2f)&&near(shift.y,.3f),"all corner constraints, duplicates do not soften");
    Plane impossible[]={{{1,0,0},1},{{-1,0,0},1}};shift={};
    check(!project(shift,impossible,2),"incompatible contacts rejected");
    State state;Room room;Point p{{.3f,0,0},.04f,Part::Hand};
    auto acquired=state.step(frame(1000000000,&p),walls,&room);
    check(acquired.valid&&acquired.count==0&&room.calls>0,"acquire verifies clear volumes without an impact");
    auto r=state.step(frame(1010000000,&p),walls,&room);check(r.valid&&!r.constrained,"free motion");
    contact_feedback::BatchGate gate;check(!gate.step(1010,1,true,r.valid,r.contacts,r.count).milliseconds,"prime feedback");
    p.position.x=.02f;r=state.step(frame(1020000000,&p),walls,&room);
    check(r.valid&&r.count==1&&near(p.position.x+r.translation.x,.041f),"swept palm remains outside wall");
    auto pulse=gate.step(1020,1,true,r.valid,r.contacts,r.count);check(pulse.amplitude>.9f,"fast raw impact strong");
    check(near(r.contacts[0].velocity.x,-28.f),"speed from raw trajectory, not clamped pose");
    const auto calls=room.calls;auto duplicate=state.step(frame(1020000000,&p),walls,&room);
    check(room.calls==calls&&duplicate.count==1,"second eye does not rerun physics");
    check(!gate.step(1020,1,true,true,duplicate.contacts,duplicate.count).milliseconds,"second eye does not rumble twice");
    for(unsigned k=1;k<20;++k){r=state.step(frame(1020000000+10000000ull*k,&p),walls,&room);
        check(r.valid&&r.count==1&&near(r.contacts[0].velocity.x,0),"held contact has zero approach speed");
        check(!gate.step(1020+10*k,1,true,r.valid,r.contacts,r.count).milliseconds,"held contact stays quiet");}
    room.fail=true;r=state.step(frame(1230000000,&p),walls,&room);check(!r.valid&&r.count==0&&!state.have,"query failure clears stale contacts");
    room.fail=false;check(!state.step(frame(1240000000,&p),walls,&room).valid,"query recovery reacquires quietly");
    room.malformed=true;check(!state.step(frame(1250000000,&p),walls,&room).valid,"bad native normals rejected");
    room.malformed=false;
    p.position.x=.3f;state.step(frame(1300000000,&p),walls,&room);
    p.position.x=-100;check(!state.step(frame(1310000000,&p),walls,&room).valid,"teleport cannot become maximum rumble");
    p.position.x=.3f;state.step(frame(1400000000,&p),walls,&room);
    r=state.step(frame(1410000000,&p,1,2),walls,&room);
    check(r.valid&&r.count==0,"epoch switch rechecks a clear pose quietly");
    auto disabled=frame(1420000000,&p);disabled.hands=disabled.weapons=false;
    check(!state.step(disabled,walls,&room).valid&&!state.have,"off clears all contact state");
    room.corner=true;p.position={.2f,.2f,0};state.step(frame(1500000000,&p),walls,&room);
    p.position={-.05f,-.05f,0};r=state.step(frame(1520000000,&p),walls,&room);
    check(r.valid&&r.count==2&&near(p.position.x+r.translation.x,.041f)&&near(p.position.y+r.translation.y,.041f),"closest queries discover both corner surfaces in one tick");
    room.corner=false;
    // Two samples of one rotating blade. Wrist barely moves but the tip hits
    // faster: the strongest incoming contact wins, without duplicate pulses.
    Point blade[]={{{.1f,0,0},.01f,Part::Weapon},{{.3f,.5f,0},.01f,Part::Weapon}};
    state.step(frame(2000000000,blade,2),walls,&room);
    blade[0].position.x=.005f;blade[1].position.x=.005f;
    r=state.step(frame(2010000000,blade,2),walls,&room);
    check(r.valid&&r.count==1&&near(r.contacts[0].velocity.x,-29.5f),"rotating weapon uses fastest contacting point");
    // Enabling while already intersecting must not create an unchecked sweep
    // origin. A coherent, explicitly provided seed can establish a safe path.
    State recovery;Point trapped{{-.1f,0,0},.04f,Part::Hand};
    auto bootstrap=frame(3000000000,&trapped);
    check(!recovery.step(bootstrap,walls,&room).valid&&!recovery.have,"inside startup has no invented safe history");
    bootstrap.hasSeed=true;bootstrap.seedTranslation={.3f,0,0};
    r=recovery.step(bootstrap,walls,&room);
    check(r.valid&&r.constrained&&near(trapped.position.x+r.translation.x,.041f),"checked seed recovers to first solid contact");
    check(r.count==1&&near(contact_feedback::approachSpeed(r.contacts[0].velocity,r.contacts[0].surfaceVelocity,r.contacts[0].normal),0),"recovery never generates impact speed");
    const auto seededCalls=room.calls;
    check(recovery.step(bootstrap,walls,&room).valid&&room.calls==seededCalls,"second eye reuses recovered pose");
    // An extended blade needs clearance too, even if its wrist seed is clear.
    Point extension[]={{{-.1f,0,0},.04f,Part::Hand},{{-.5f,.2f,0},.02f,Part::Weapon}};
    bootstrap=frame(3100000000,extension,2);bootstrap.hasSeed=true;bootstrap.seedTranslation={.3f,0,0};
    check(!recovery.step(bootstrap,walls,&room).valid&&!recovery.have,"seed verifies every blade sample, not wrist only");
    bootstrap.seedTranslation={.7f,0,0};r=recovery.step(bootstrap,walls,&room);
    check(r.valid&&r.constrained&&near(extension[1].position.x+r.translation.x,.021f),"one translation keeps hand and blade coherent");
    bootstrap.sample+=10000000;bootstrap.epoch++;bootstrap.seedTranslation={2,0,0};
    check(!recovery.step(bootstrap,walls,&room).valid,"unbounded recovery correction refused");
    // A slow press produces a smaller pulse than a fast strike.
    check(contact_feedback::impact(.2f).amplitude<contact_feedback::impact(2.f).amplitude,"impact strength follows speed");
    std::puts("contact constraints: swept volume oracle, corner, rotation, haptics, lifecycle PASS");
}
