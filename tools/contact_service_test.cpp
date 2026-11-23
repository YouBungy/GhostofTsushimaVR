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
int main(){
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
