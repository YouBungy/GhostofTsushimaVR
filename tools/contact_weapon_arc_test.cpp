#include "../mod/src/contact_blade_anchor.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace contact_runtime;
using contact_constraints::Hit;

static Frame blade(float angle,float x,uint64_t tick){
    Frame f; f.epoch=1; f.tick=tick; f.time=1000000000ull+tick*16000000ull;
    f.weapons=true; f.playerBlade=true;
    Hand &h=f.hand[f.holder]; h.valid=true; h.item=314; h.weapons=1;
    h.wrist=h.palm={x,0,0};
    const V direction{std::cos(angle),std::sin(angle),0};
    h.weapon[0]={add(h.wrist,mul(direction,.05f)),add(h.wrist,mul(direction,.98f)),
                 .004f,.93f,false,{0,0,.009f}};
    return f;
}

static std::shared_ptr<Scene> post(uint64_t time,Kind kind=Kind::World,float x=.88f,float half=.09f){
    auto scene=std::make_shared<Scene>();
    scene->epoch=1; scene->time=time; scene->complete=true;
    scene->minimum={-2,-2,-2}; scene->maximum={2,2,2};
    auto wall=std::make_shared<contact_scene::Surface>(); wall->id=927; wall->kind=kind;
    const contact_scene::Triangle faces[]={
        {{x,-half,-.06f},{x,half,-.06f},{x,half,.06f}},
        {{x,-half,-.06f},{x,half,.06f},{x,-half,.06f}}};
    assert(wall->mesh.build(faces,2)); scene->surfaces.push_back(wall); return scene;
}

static void checkArc(){
    const Frame before=blade(-1.04719755f,0,1),after=blade(1.04719755f,0,2);
    auto world=post(after.time);
    // The straight sweep of both endpoint poses lies entirely at x <= 0.49 m.
    for(const auto *f:{&before,&after})assert(f->hand[1].weapon[0].b.x<.491f);
    assert(!clearGripPath(before,after,*world));
    Hit hit;assert(firstWorldStop(before,after,*world,nullptr,hit));
    assert(hit.touching&&hit.surface==927&&hit.fraction>.35f&&hit.fraction<.55f);
    assert(std::fabs(hit.point.x-.88f)<.002f&&std::fabs(length(hit.normal)-1)<.001f);
    contact_blade_anchor::Station station;
    assert(contact_blade_anchor::nearest(before.hand[1],after.hand[1],hit,station));
    assert(station.along>.84f&&station.along<.99f);
    std::printf("120-degree sweep: obstacle %llu, frame fraction %.5f, section %.5f, normal %.3f %.3f %.3f\n",
                static_cast<unsigned long long>(hit.surface),hit.fraction,station.along,hit.normal.x,hit.normal.y,hit.normal.z);
    Frame stopped=before;stopped.time=after.time;stopped.tick=after.tick;
    auto touch=contact_blade_anchor::feedback(before,before,after,stopped,hit);
    assert(touch.motionKnown&&contact_feedback::approachSpeed(touch)>50.f&&touch.shownSlide==0);
    contact_feedback::BatchGate motor;
    motor.step(1000,before.epoch,true,true,nullptr,0);
    auto pulse=motor.step(1016,before.epoch,true,true,&touch,1);
    assert(pulse.amplitude>0&&pulse.milliseconds>0);
    Frame same=after;same.time+=16000000;++same.tick;
    Frame planted=stopped;planted.time=same.time;planted.tick=same.tick;
    const auto hold=contact_blade_anchor::feedback(after,stopped,same,planted,hit);
    assert(hold.motionKnown&&contact_feedback::approachSpeed(hold)==0&&hold.shownSlide==0);
    assert(!motor.step(1032,after.epoch,true,true,&hold,1).milliseconds);
    const auto noHistory=contact_blade_anchor::feedback(Frame{},before,after,stopped,hit);
    assert(!noHistory.motionKnown);
    // A skeleton copy can move between input samples, including the last copy
    // immediately before the next controller update. Only physical samples can
    // trigger an impact, while the displayed blade determines scrape speed.
    Frame copied=before;
    copied.time+=8000000; ++copied.tick;
    const auto afterCopy=contact_blade_anchor::feedback(before,copied,after,stopped,hit);
    assert(afterCopy.motionKnown&&std::fabs(afterCopy.velocity.x-touch.velocity.x)<.0001f&&afterCopy.shownSlide==0);
    copied.time=after.time;
    const auto simultaneous=contact_blade_anchor::feedback(before,copied,after,stopped,hit);
    assert(simultaneous.motionKnown&&simultaneous.shownSlide==0);
    ++copied.time;
    assert(!contact_blade_anchor::feedback(before,copied,after,stopped,hit).motionKnown);
    copied.time=before.time-1;
    assert(!contact_blade_anchor::feedback(before,copied,after,stopped,hit).motionKnown);
    std::printf("Measured station approach %.2f m/s; first impact %.3f x %u ms, held slide %.3f\n",
                contact_feedback::approachSpeed(touch),pulse.amplitude,pulse.milliseconds,hold.shownSlide);
    auto actors=post(after.time,Kind::ActorAttachment);
    assert(!firstWorldStop(before,after,*actors,nullptr,hit));
    world->surfaces.clear();
    assert(clearGripPath(before,after,*world)&&!firstWorldStop(before,after,*world,nullptr,hit));
    // A linear thrust still uses the original swept volume.
    Frame from=blade(0,-.24f,1),to=blade(0,.13f,2);
    world=post(to.time);assert(firstWorldStop(from,to,*world,nullptr,hit)&&hit.surface==927);
}

static void checkOrdinaryFastTurn(){
    Frame a=blade(-.20943951f,0,1),b=blade(.20943951f,0,2);
    b.time=a.time+40000000u;
    const auto world=post(b.time,Kind::World,.976f,.018f);
    assert(a.hand[1].weapon[0].b.x+a.hand[1].weapon[0].radius<.976f);
    Hit h;assert(!clearGripPath(a,b,*world)&&firstWorldStop(a,b,*world,nullptr,h));
    Frame stop=a;stop.time=b.time;stop.tick=b.tick;
    const auto motion=contact_blade_anchor::feedback(a,a,b,stop,h);
    const float approach=contact_feedback::approachSpeed(motion);
    assert(motion.motionKnown&&approach>1&&approach<12&&motion.shownSlide==0);
    std::printf("24-degree turn in 40 ms: returned normal at %.3f, approach %.2f m/s\n",h.fraction,approach);
}

static void checkBinding(){
    Frame a=blade(0,0,1),b=blade(0,0,2);
    Hand &old=a.hand[1],&now=b.hand[1];
    old.weapons=now.weapons=2;
    old.weapon[0].b={.5f,0,0};
    old.weapon[1]={{.5f,0,0},{.9f,.04f,0},.003f,.45f,false,{0,0,.014f}};
    now.weapon[0]=old.weapon[0]; now.weapon[1]=old.weapon[1];
    Hit h;h.touching=true;h.fraction=0;h.normal={1,0,0};
    h.point=contact_blade_anchor::point(old.weapon[1],.75f,-1);
    const V socketChange{-.04f,.05f,.025f};
    for(unsigned i=0;i<now.weapons;++i){
        now.weapon[i].a=add(now.weapon[i].a,socketChange);
        now.weapon[i].b=add(now.weapon[i].b,socketChange);
    }
    contact_blade_anchor::Station s;
    assert(contact_blade_anchor::nearest(old,now,h,s)&&s.piece==1&&std::fabs(s.along-.75f)<.0001f&&s.rail==-1);
    const V requested=contact_blade_anchor::point(now.weapon[1],s.along,s.rail);
    const V tangent{0,socketChange.y,socketChange.z};
    V wrist{};
    const fbik::Rot identity{{1,0,0,0,1,0,0,0,1}};
    assert(contact_blade_anchor::wrist(old,now,h,identity,false,wrist));
    assert(length(sub(add(wrist,requested),h.point))<.00001f);
    assert(contact_blade_anchor::wrist(old,now,h,identity,true,wrist));
    assert(length(sub(add(wrist,requested),add(h.point,tangent)))<.00001f);
    const V x{1,0,0},y{0,1,0};
    const auto turn=fbik::arc(&x.x,&y.x);
    assert(contact_blade_anchor::wrist(old,now,h,turn,false,wrist));
    assert(length(sub(add(wrist,BladeTurn::rotate(turn,requested)),h.point))<.00001f);
    // A partly absorbed scrape follows only how far the visible edge travelled.
    Frame slide=b;
    for(unsigned i=0;i<slide.hand[1].weapons;++i){
        slide.hand[1].weapon[i].a=add(old.weapon[i].a,mul(tangent,.25f));
        slide.hand[1].weapon[i].b=add(old.weapon[i].b,mul(tangent,.25f));
    }
    const auto drag=contact_blade_anchor::feedback(a,a,b,slide,h);
    assert(drag.motionKnown&&drag.shownSlide>0);
    assert(std::fabs(drag.shownSlide-length(mul(tangent,.25f))/.016f)<.0001f);
    auto copied=a;
    copied.time+=8000000;
    const auto afterCopy=contact_blade_anchor::feedback(a,copied,b,slide,h);
    assert(afterCopy.motionKnown&&std::fabs(afterCopy.shownSlide-length(mul(tangent,.25f))/.008f)<.0001f);
    ++now.item;
    assert(!contact_blade_anchor::wrist(old,now,h,identity,true,wrist));
    std::puts("Curved blade, calibrated edge, rigid pivot, sliding and item replacement passed.");
}

static void checkObliqueFiniteFace(){
    auto world=post(1000000000ull,Kind::World,0,.005f);
    Point p{{.005f,.03f,0},.04f,Part::Weapon};
    p.along={.015f,.03f,0};p.across={0,0,.004f};p.skin=.002f;
    const auto query=[&](){
        const contact_constraints::Sweep path{p.position,p.position,p.radius,Part::Weapon,0,0,&p,&p};
        contact_geometry::Touch hit{};float adjust=0;V delta{};
        return contact_scene::panelSweep(*world->surfaces[0],path,hit,adjust,delta,true);
    };
    // One corner projects onto the post from 1 cm behind it. The closest
    // actual blade material is clear: its center plane crosses at y=2 cm.
    assert(query()==contact_geometry::Status::Miss);
    p.position.y-=.02f;
    assert(query()==contact_geometry::Status::Hit);
}

namespace ownerSweepChecks {
using namespace contact_runtime;
constexpr uint64_t tA=1000000000,tB=1040000000;
static Frame pose(float radians,float x,uint64_t when){
    Frame f{}; f.epoch=1; f.time=when; f.tick=when==tA?1:2; f.weapons=f.playerBlade=true;
    auto &h=f.hand[f.holder];h.valid=true;h.item=314;h.weapons=1;h.wrist=h.palm={x,0,0};
    const V v{cosf(radians),sinf(radians),0};
    h.weapon[0]={add(h.wrist,mul(v,.05f)),add(h.wrist,mul(v,.98f)),.004f,.93f,false,{0,0,.009f}};
    return f;
}
static Scene torso(float start,float end,Kind owner,float radius=.08f){
    Scene s{};s.epoch=1;s.time=tB;s.complete=true;s.minimum={-3,-3,-3};s.maximum={3,3,3};
    auto part=std::make_shared<contact_scene::Surface>();part->id=123;part->kind=owner;
    part->form=contact_scene::Form::Capsule;part->parts=2;
    part->bodyHistory=true;part->bodyPreviousTime=tA;part->bodyTime=tB;
    part->bodyPreviousA={start,0,-.18f};part->bodyPreviousB={start,0,.18f};part->bodyPreviousRadius=radius;
    part->a={end,0,-.18f};part->b={end,0,.18f};part->radius=radius;
    s.surfaces.push_back(part);return s;
}
static void testPlantedBladeTurningAcrossForearm(){
    for(bool wood:{false,true})for(bool support:{false,true})for(unsigned hz:{72u,90u,120u}){
        const auto next=tA+1000000000ull/hz;
        auto a=pose(-1.04719755f,0,tA),b=pose(1.04719755f,0,next);
        a.support=b.support=support;
        auto &start=a.hand[1],&end=b.hand[1];
        if(wood){start.weapon[0].halfWidth=end.weapon[0].halfWidth={};}
        const auto tip=start.weapon[0].b;
        auto scene=torso(0,0,Kind::Player,.08f);
        auto arm=std::make_shared<contact_scene::Surface>(*scene.surfaces.front());
        arm->a=arm->bodyPreviousA={tip.x+.08f,tip.y-.004f,-.1f};
        arm->b=arm->bodyPreviousB={tip.x+.08f,tip.y-.004f,.1f};
        arm->bodyTime=scene.time=next;
        scene.surfaces[0]=arm;
        if(support){a.hand[0].valid=b.hand[0].valid=true;a.hand[0].wrist=b.hand[0].wrist={-.2f,0,0};}
        const contact_scene::QueryContext ctx{&scene,1,next,false,true};
        const BladeTurn turn(start,end);
        assert(turn.crossesBody(start,end,ctx,tA,next));
        assert(!clearGripPath(a,b,scene,nullptr,false,true));
        // The reverse turn goes away from the first contact. A tangential
        // withdrawal must remain available while the grip is under pressure.
        auto away=pose(-1.60f,0,next);
        if(wood)away.hand[1].weapon[0].halfWidth={};
        away.support=support;
        if(support)away.hand[0]=b.hand[0];
        assert(!BladeTurn(start,away.hand[1]).crossesBody(start,away.hand[1],ctx,tA,next));
    }
}
static void testArcAgainstMovingOwner(){
    for(auto kind:{Kind::Player,Kind::Living,Kind::ActorAttachment})for(float root:{0.f,.30f,-.22f}){
        const auto a=pose(-1.04719755f,0,tA),b=pose(1.04719755f,root,tB);
        const auto scene=torso(.91f,.91f+root,kind);
        // At the midpoint the tip reaches x=0.98 relative to the actor; both endpoints are below x=0.49.
        const bool clears=clearGripPath(a,b,scene,nullptr,false,true);
        assert(clears==(kind!=Kind::Player));
    }
    auto a=pose(-1.04719755f,0,tA),b=pose(1.04719755f,.28f,tB);
    const auto safe=torso(1.11f,1.39f,Kind::Player);
    assert(clearGripPath(a,b,safe,nullptr,false,true));
}
}

int main(){
    ownerSweepChecks::testArcAgainstMovingOwner();ownerSweepChecks::testPlantedBladeTurningAcrossForearm();
    checkArc();checkOrdinaryFastTurn();checkBinding();checkObliqueFiniteFace();}
