#include "../mod/src/contact_service.h"
#include <cassert>
#include <cstdio>
using namespace contact_service;
static Request request(uint64_t epoch,uint64_t time){return {epoch,time,0,0x10000,0x20000,100,{10000,20000,30000},{9900,19900,29900},{10100,20100,30100}};}
static std::shared_ptr<contact_capture::Batch> copied(const Request &r,bool ok=true){
    auto b=std::make_shared<contact_capture::Batch>();b->units=r.units;b->originNative=r.origin;
    b->minimumNative=r.minimum;b->maximumNative=r.maximum;b->complete=ok;
    b->status=ok?contact_capture::Status::Ok:contact_capture::Status::Unavailable;
    contact_capture::Shape ball;ball.id=1;ball.owner=0;ball.type=1;ball.kind=contact_constraints::Kind::World;
    ball.round={1,2,0,8,1,r.origin,{{20,0,0},{0,20,0},{0,0,20}}};b->shapes.push_back(ball);
    return b;
}
static void verifyHeldContact(){
    Service service;Request pose=request(1,1100000000),claimed;
    const auto publish=[&](float cm=0,bool remove=false){
        assert(service.submit(pose)&&service.begin(pose.time,claimed));
        auto batch=copied(claimed);batch->shapes[0].round.center.x+=cm;
        if(remove)batch->shapes.clear();
        assert(service.finish(claimed,pose.time,batch)&&service.prepare());
    };
    const auto localScene=[&](){
        contact_scene::Scene local;local.playerOnly=true;local.time=pose.time;local.epoch=pose.epoch;
        local.origin=contact_constraints::mul(pose.origin,1/pose.units);
        local.minimum={-4,-4,-4};local.maximum={4,4,4};return local;
    };
    contact_runtime::Frame frame;frame.hands=frame.weapons=true;frame.hand[1].item=31;
    contact_runtime::Output out;out.valid[1]=true;auto &contact=out.contact[1];contact.constrained=true;
    contact.count=1;contact.contacts[0].surface=1;contact.worldParts[0]=2; // right blade only
    HeldWorld held;Service::Snapshot shot;
    publish();assert(service.acquire(pose,shot)==Service::Access::Ready);
    held.remember(&shot,frame,out);auto cold=localScene();
    assert(!held.append(service,pose,frame,cold)); // first observation has no measured velocity
    pose.time+=14000000;publish();assert(service.acquire(pose,shot)==Service::Access::Ready);
    held.remember(&shot,frame,out);
    pose.time+=180000000;
    Service::Snapshot fresh;assert(service.acquire(pose,fresh)==Service::Access::Missing);
    assert(!service.valid(shot,pose)); // full-world freshness remains mandatory
    auto local=localScene();assert(held.append(service,pose,frame,local)&&!local.complete);
    contact_scene::QueryContext ctx{&local,1,pose.time,true,true};
    using namespace contact_constraints;
    const auto test=[&](unsigned hand,Part part,float start){
        ctx.handMask=1u<<hand;
        Sweep path{add(local.origin,{start,0,0}),local.origin,.02f,part};Hit hit;
        assert(contact_scene::query(&ctx,&path,1,&hit));return hit.touching;
    };
    assert(test(1,Part::Weapon,-.45f)&&!test(1,Part::Hand,-.45f)&&!test(0,Part::Weapon,-.45f));
    assert(!test(1,Part::Weapon,-1.5f)); // outside original copied geometry
    auto copy=held;copy.remember(nullptr,frame,{});auto withdrawn=localScene();
    assert(!copy.append(service,pose,frame,withdrawn));
    copy=held;auto changed=frame;++changed.hand[1].item;auto itemChange=localScene();
    assert(!copy.append(service,pose,changed,itemChange));
    copy=held;changed=frame;changed.support=true;auto taken=localScene();
    assert(!copy.append(service,pose,changed,taken));
    copy=held;auto other=pose;++other.epoch;auto reset=localScene();
    assert(!copy.append(service,other,frame,reset));
    // A fresh empty native snapshot, including one arriving during IK, revokes the hold.
    publish(0,true);assert(!held.current(service,pose));
    auto removed=localScene();assert(!held.append(service,pose,frame,removed));
    pose.time+=14000000;publish();pose.time+=14000000;publish(2);
    assert(service.acquire(pose,shot)==Service::Access::Ready);held.remember(&shot,frame,out);
    auto moving=localScene();assert(!held.append(service,pose,frame,moving));
    pose.time+=14000000;publish(2);assert(service.acquire(pose,shot)==Service::Access::Ready);
    held.remember(&shot,frame,out);assert(held.current(service,pose));
    service.submit({});assert(!held.current(service,pose)); // native/scene invalidation
    std::puts("Held world contact: static material, hand and part ownership, original coverage, release, grip, epoch, motion and removal PASS");
}
static void verifyRefresh(){
    Service service;Request claimed;Service::Snapshot solved;
    uint64_t t=7000000000;
    auto publish=[&](Request r,bool remove=false,bool move=false){
        assert(service.submit(r)&&service.begin(r.time,claimed));
        auto batch=copied(claimed);
        if(remove)batch->shapes.clear();
        if(move)batch->shapes[0].round.center.x+=25;
        assert(service.finish(claimed,r.time,batch)&&service.prepare());
    };
    auto pose=request(1,t);publish(pose);t+=15000000;pose.time=t;publish(pose);
    assert(service.acquire(pose,solved)==Service::Access::Ready);
    contact_scene::SweptBounds tested;
    tested.include({{-.2f,0,0},{.15f,0,0},.05f,contact_constraints::Part::Hand});
    auto next=pose;next.time=t+1000000;next.minimum.x+=25;publish(next);
    assert(!service.valid(solved,pose)&&service.validAtCommit(solved,pose,tested));
    contact_scene::SweptBounds uncovered=tested;
    uncovered.include({{-.8f,0,0},{0,0,0},.05f,contact_constraints::Part::Weapon});
    assert(!service.validAtCommit(solved,pose,uncovered));
    next.time+=1000000;publish(next);
    assert(!service.validAtCommit(solved,pose,tested)); // no jumps over an unverified publication
    pose=next;assert(service.acquire(pose,solved)==Service::Access::Ready);
    next.time+=1000000;publish(next,false,true);
    assert(!service.validAtCommit(solved,pose,tested)); // same id, moved solid
    pose=next;assert(service.acquire(pose,solved)==Service::Access::Ready);
    next.time+=1000000;publish(next,false,true);
    assert(!service.validAtCommit(solved,pose,tested)); // moving-to-stationary changes impact evidence
    pose=next;assert(service.acquire(pose,solved)==Service::Access::Ready);
    next.time+=1000000;publish(next,true);
    assert(!service.validAtCommit(solved,pose,tested));
    // The worker finishes a copy after the game sampled its hands. Unchanged
    // geometry certifies the older sample without moving its time forwards.
    Service future;auto r=request(9,t);Service::Snapshot old;
    assert(future.submit(r)&&future.begin(r.time,claimed)&&future.finish(claimed,r.time,copied(claimed))&&future.prepare());
    r.time+=5000000;
    assert(future.submit(r)&&future.begin(r.time,claimed)&&future.finish(claimed,r.time,copied(claimed))&&future.prepare());
    assert(future.acquire(r,old)==Service::Access::Ready);
    assert(future.begin(r.time,claimed)&&future.finish(claimed,r.time+1000000,copied(claimed))&&future.prepare());
    r.time+=500000;
    assert(future.acquire(r,old)==Service::Access::Ready&&future.validAtCommit(old,r,tested));
    uncovered.include({{-1.f,0,0},{0,0,0},.05f,contact_constraints::Part::Weapon});
    assert(!future.validAtCommit(old,r,uncovered));
}
static void verifyPartialRefresh() {
    Service service;
    uint64_t time = 11000000000ull;
    Request pose = request(12, time);
    const auto publish = [&](float unknownX, uint64_t finishDelay=0) {
        Request claimed;
        assert(service.submit(pose) && service.begin(pose.time, claimed));
        auto batch = copied(claimed);
        // A degenerate native ellipsoid has a finite enclosure but no usable surface.
        // Include a separate, valid, stationary collider in the same acquisition.
        auto bad = batch->shapes[0];
        bad.id = bad.round.collider = 3;
        bad.round.center.x += unknownX;
        bad.round.axes[2] = {};
        batch->shapes.push_back(bad);
        assert(service.finish(claimed, pose.time+finishDelay, batch) && service.prepare());
        const auto scene = service.read(pose.epoch, pose.time+finishDelay);
        assert(scene && scene->surfaces.size() == 1 && scene->unavailable.size() == 1);
    };
    contact_scene::SweptBounds hand;
    hand.include({{-.2f,0,0},{.15f,0,0},.05f,contact_constraints::Part::Hand});
    publish(85);
    pose.time += 14000000;
    publish(85);
    Service::Snapshot old;
    assert(service.acquire(pose, old) == Service::Access::Ready);
    auto before = pose;
    pose.time += 14000000;
    publish(75);
    assert(service.validAtCommit(old, before, hand));
    // The same prior pose can be validated provisionally if a new world arrived
    // while the game was sampling it. Every final sweep still needs clearance.
    assert(service.acquire(pose,old)==Service::Access::Ready);
    before=pose;
    publish(75,2000000);
    before.time += 1000000;
    assert(service.acquire(before, old) == Service::Access::Ready && service.validAtCommit(old,before,hand));
    contact_scene::SweptBounds reachesUnknown = hand;
    reachesUnknown.include({{.3f,0,0},{.9f,0,0},.02f,contact_constraints::Part::Weapon});
    assert(!service.validAtCommit(old,before,reachesUnknown));
    pose.time+=14000000;
    assert(service.acquire(pose,old)==Service::Access::Ready);
    before=pose;
    pose.time += 14000000;
    publish(25); // just the sphere radius touches the new unknown limits
    assert(!service.validAtCommit(old,before,hand));
    assert(service.acquire(pose,old)==Service::Access::Ready);
    before=pose;
    pose.time+=14000000;
    publish(85);
    assert(!service.validAtCommit(old,before,hand)); // crossed unknown space in the older scene
}
static void verifyWorkerCadence(){
    Service service;
    Request claimed,pose=request(1,1000000000);
    const auto publish=[&](){
        assert(service.submit(pose)&&service.begin(pose.time,claimed,true));
        assert(service.finish(claimed,pose.time,copied(claimed))&&service.prepare());
    };
    publish();
    pose.time+=11000000;
    assert(service.submit(pose)&&!service.begin(pose.time,claimed,true));
    pose.maximum.y+=36; // Rapid extension requests new coverage without waiting.
    publish();
    pose.time+=39000000;
    assert(service.submit(pose)&&!service.begin(pose.time,claimed,true));
    pose.time+=1000000;
    publish();
    pose.time+=1000000;
    ++pose.epoch;
    publish();
    service.submit({});
    pose.time+=1000000;
    publish();
    puts("PASS: bounded static scene capture cadence, fast motion, epoch and invalidation");
}

static void verifyMovingCoverage(){
    using contact_cache::Triangle;using contact_constraints::Part;using contact_constraints::Kind;
    const auto terrain=[](int x0,int x1,bool hole){
        contact_capture::Shape shape;shape.kind=Kind::World;shape.type=3;shape.flags=8;shape.id=17;
        for(int x=x0;x<x1;++x)for(int y=-3;y<4;++y){
            if(hole&&x==0&&y==0)continue;
            const float a=x*.25f,b=(x+1)*.25f,c=y*.25f,d=(y+1)*.25f;
            shape.terrain.push_back({{a,c,0},{b,c,0},{b,d,0}});
            shape.terrain.push_back({{a,c,0},{b,d,0},{a,d,0}});
        }
        return shape;
    };
    Service service;Request r=request(4,2200000000ull),claim;Service::Snapshot stable;
    r.minimum={r.origin.x-300,r.origin.y-300,r.origin.z-300};
    r.maximum={r.origin.x+300,r.origin.y+300,r.origin.z+300};
    const auto publish=[&](int x,int last,int distant,bool hole){
        assert(service.submit(r)&&service.begin(r.time,claim));
        auto b=copied(r);b->shapes[0].round.center.x+=distant;
        b->shapes.insert(b->shapes.begin(),terrain(x,last,hole));
        assert(service.finish(claim,r.time,b)&&service.prepare());
    };
    publish(-5,5,170,false);r.time+=11000000;publish(-5,5,170,false);
    unsigned accepted=0;
    for(unsigned i=0;i<24;++i){
        assert(service.acquire(r,stable)==Service::Access::Ready);
        const Request atStart=r;
        const float y=.10f+.03f*std::sin(.1f*i);
        contact_scene::SweptBounds hand;hand.include({{.10f,y,.10f},{.12f,y,-.04f},.015f,Part::Hand});
        contact_scene::SweptBounds blade;blade.include({{.10f,y,.20f},{.20f,y,-.16f},.04f,Part::Weapon});
        for(const auto part:{Part::Hand,Part::Weapon}){
            contact_scene::QueryContext context{stable.scene.get(),4,r.time,true,true};
            const contact_constraints::Sweep path{{100.10f,200+y,300.1f},{100.12f,200+y,299.96f},.015f,part};
            contact_constraints::Hit hit;assert(contact_scene::query(&context,&path,1,&hit)&&hit.touching&&hit.surface==17);
        }
        r.time+=11000000;publish(i%2?-5:-4,i%2?5:6,170+i%3,false);
        accepted+=service.validAtCommit(stable,atStart,hand);
        accepted+=service.validAtCommit(stable,atStart,blade);
    }
    std::printf("moving coverage: %u/48 stationary ground contacts retained across recrops and a remote prop\n",accepted);
    std::fflush(stdout);assert(accepted==48);
    assert(service.acquire(r,stable)==Service::Access::Ready);
    auto prior=r;r.time+=11000000;publish(-5,5,170,true);
    contact_scene::SweptBounds hitHole;hitHole.include({{.1f,.1f,.1f},{.15f,.1f,-.05f},.01f,Part::Hand});
    assert(!service.validAtCommit(stable,prior,hitHole));
    assert(service.acquire(r,stable)==Service::Access::Ready);prior=r;r.time+=11000000;publish(-5,5,-170,true);
    assert(!service.validAtCommit(stable,prior,hitHole)); // the translating prop crossed the path
    // An expired full snapshot can continue a previously confirmed contact
    // on a stationary old face. The newly streamed row has no motion history.
    r.time+=11000000;publish(-5,5,170,false);r.time+=11000000;publish(-4,6,170,false);
    assert(service.acquire(r,stable)==Service::Access::Ready);
    contact_runtime::Frame frame;frame.hands=frame.weapons=true;frame.hand[1].item=18;
    contact_runtime::Output contact;contact.valid[0]=contact.valid[1]=true;
    for(unsigned side=0;side<2;++side){
        contact.contact[side].constrained=true;contact.contact[side].count=1;
        contact.contact[side].contacts[0].surface=17;contact.contact[side].worldParts[0]=side?2:1;
    }
    HeldWorld held;held.remember(&stable,frame,contact);r.time+=115000000;
    Service::Snapshot expired;assert(service.acquire(r,expired)==Service::Access::Missing);
    contact_scene::Scene retained;retained.epoch=r.epoch;retained.time=r.time;retained.playerOnly=true;
    retained.origin=contact_constraints::mul(r.origin,1/r.units);retained.minimum={-3,-3,-3};retained.maximum={3,3,3};
    assert(held.append(service,r,frame,retained));
    contact_scene::QueryContext scope{&retained,r.epoch,r.time,true,true};
    for(unsigned side=0;side<2;++side)for(float x:{.10f,1.40f}){
        scope.handMask=1u<<side;
        contact_constraints::Sweep path{{100+x,200.1f,300.12f},{100+x,200.1f,299.92f},.012f,side?Part::Weapon:Part::Hand};
        bool unresolved=false;scope.crossedUnresolved=&unresolved;scope.observedSurfacesOnly=false;
        contact_constraints::Hit hit;assert(contact_scene::query(&scope,&path,1,&hit)==(x<1));
        assert(unresolved==(x>1));
        unresolved=false;scope.observedSurfacesOnly=true;
        assert(contact_scene::query(&scope,&path,1,&hit)&&unresolved==(x>1));
        assert(hit.touching==(x<1)&&(!hit.touching||hit.motionKnown));
    }
    std::puts("coverage controls: local hole, crossing prop, stale mixed terrain, new faces and left/right part ownership");
}

int main(){
    verifyMovingCoverage();
    verifyWorkerCadence();
    verifyHeldContact();
    verifyRefresh();
    verifyPartialRefresh();
    Service s;uint64_t now=1000000000;Request capture;
    assert(!s.begin(now,capture)&&!s.read(1,now));
    assert(s.submit(request(1,now))&&s.begin(now,capture));
    Request busy;assert(!s.begin(now,busy));
    auto b=copied(capture);b->source.context=(void*)1;b->source.classification=(void*)2;
    assert(s.finish(capture,now,b)&&!b->source.context&&!b->source.classification);
    assert(!s.begin(now,busy)&&!s.read(1,now)); // copied bytes are not a prepared scene
    assert(s.prepare());auto first=s.read(1,now);assert(first&&first->surfaces.size()==1);
    assert(!s.begin(now,busy)); // do not repeat one request on unrelated engine calls
    now+=20000000;assert(s.submit(request(1,now))&&s.begin(now,capture));
    assert(s.finish(capture,now,copied(capture,false))&&!s.read(1,now)); // invalid immediately, before worker runs
    assert(!s.prepare()&&!s.read(1,now));
    assert(first->surfaces.size()==1); // immutable old reader still owns its geometry
    now+=20000000;assert(s.submit(request(1,now))&&s.begin(now,capture));
    assert(s.submit(request(2,now+1))&&!s.finish(capture,now+1,copied(capture))&&!s.read(2,now+1));
    assert(s.begin(now+1,capture)&&s.finish(capture,now+1,copied(capture))&&s.prepare()&&s.read(2,now+1));
    auto torn=request(2,now+2);++torn.model;
    assert(!s.submit(torn)&&!s.read(2,now+2));
    ++torn.time;assert(!s.submit(torn)); // a retry cannot bypass the required new epoch
    assert(!s.submit(request(1,now+3))); // old owner's late producer cannot resume
    now+=20000000;assert(s.submit(request(3,now))&&s.begin(now,capture));
    assert(!s.submit({})&&!s.finish(capture,now,copied(capture))); // disabled while native query was active
    assert(s.submit(request(3,now+1))&&!s.read(3,now+1)); // re-enable must wait for a fresh acquisition
    now+=20000000;assert(s.submit(request(4,now))&&!s.begin(now+100000001,capture));
    assert(s.begin(now,capture));auto mismatch=copied(capture);mismatch->maximumNative.x+=1;
    assert(s.finish(capture,now,mismatch)&&!s.prepare()&&!s.read(4,now));
    auto huge=request(5,now+1);huge.maximum.x+=10000;assert(!s.submit(huge));
    puts("contact service: physics copy/worker/IK boundaries, bounded queue, stale epochs, invalidation, immutable reader ownership PASS");
}
