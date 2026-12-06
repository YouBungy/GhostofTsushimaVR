// Appended to the actual adapter fixture by contact_contention_test.py.
// Waiting below only controls the TEST thread that owns the service mutex;
// production acquire/apply does not wait or spin.
#include <thread>
#include <string>
static std::atomic<bool> testHoldPrepared{false},testPrepared{false},testReleasePrepared{false};
void contactTestAfterPrepare(){
    if(!testHoldPrepared)return;testPrepared=true;
    while(!testReleasePrepared.load())std::this_thread::yield();
}
struct HeldServiceLock {
    std::atomic<bool> held{false},release{false};std::thread worker;
    HeldServiceLock():worker([this]{std::unique_lock<std::mutex> guard(contact_control::service.lock);
        held=true;while(!release.load())std::this_thread::yield();}){
        while(!held.load())std::this_thread::yield();
    }
    ~HeldServiceLock(){release=true;worker.join();}
};
static std::vector<float> raw;
static float corrected=0;
static void restoreRaw(){memcpy(fp::pose,raw.data(),raw.size()*sizeof(float));++clockMs;}
static void unchanged(bool requireReset=false){
    assert(!memcmp(fp::pose,raw.data(),raw.size()*sizeof(float)));
    for(unsigned h=0;h<2;++h){
        // A fresh player-only rig may arm the next physical impact with an
        // empty sample. An unavailable world can never produce a wall pulse.
        assert(vrin::feedback[h].count==0&&vrin::lastImpact[h].amplitude==0);
        if(requireReset)assert(!vrin::feedback[h].valid);
    }
}
static void prime(){
    fp::initialize();raw.assign(fp::pose,fp::pose+fp::count*16);
    contact_control::hands=true;contact_control::enabled=true;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));provideWorld();clockMs+=16;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));
    auto N=(float*)(fp::node+0x150);N[12]=15;clockMs+=16;
    assert(fp::applyContact(fp::node,fp::pose,fp::count,1,false));
    corrected=fp::pose[8*16+12];assert(corrected<raw[8*16+12]-.1f);restoreRaw();
}
#ifndef CONTACT_BASELINE
static std::shared_ptr<contact_capture::Batch> batch(const contact_service::Request &r){
    auto b=std::make_shared<contact_capture::Batch>();b->complete=true;b->status=contact_capture::Status::Ok;
    b->units=r.units;b->originNative=r.origin;b->minimumNative=r.minimum;b->maximumNative=r.maximum;return b;
}
#endif
int main(int argc,char **argv){
    assert(argc==2);const std::string mode=argv[1];prime();auto &service=contact_control::service;
    if(mode=="busy"){
        const auto old=service.read(fp::contacts::epoch,sampleNs());assert(old&&old->complete);
        assert(sampleNs()-old->time==33000000ull);const float *N=(float*)(fp::node+0x150);
        float nodeBefore[16];memcpy(nodeBefore,N,64);
        {HeldServiceLock locked;const bool moved=fp::applyContact(fp::node,fp::pose,fp::count,1,false);
#ifdef CONTACT_BASELINE
            assert(!moved);unchanged();
            puts("EXPECTED BEFORE-FAIL: a 33ms complete wall scene is dropped solely because the service mutex is busy.");
#else
            assert(moved&&fp::pose[8*16+12]<raw[8*16+12]-.1f);
            assert(vrin::feedback[0].valid&&vrin::feedback[1].valid);
            const auto completed=std::vector<float>(fp::pose,fp::pose+fp::count*16);const auto calls=vrin::calls;
            fineNs+=1000000;assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));
            assert(vrin::calls==calls&&!memcmp(completed.data(),fp::pose,completed.size()*sizeof(float)));
            // Distinct high-rate raw pose, same coarse uptime millisecond.
            fineNs+=7333333;++frameOffset;memcpy(fp::pose,raw.data(),raw.size()*sizeof(float));
            assert(fp::applyContact(fp::node,fp::pose,fp::count,1,false));
            assert(fp::pose[8*16+12]<raw[8*16+12]-.1f);
            puts("AFTER-PASS: fresh busy scene keeps wall contact; distinct 120Hz pose resolves; duplicate edited pose never accumulates.");
#endif
            assert(!memcmp(nodeBefore,N,64));
        }
        assert(service.read(fp::contacts::epoch,sampleNs())==old);return 0;
    }
#ifndef CONTACT_BASELINE
    if(mode=="stale"){
        clockMs=1101;HeldServiceLock locked;
        assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));unchanged();
    }else if(mode=="disabled"||mode=="cut"||mode=="bow"||mode=="throwable"){
        const auto prior=fp::contacts::captured;
        {HeldServiceLock locked;
            if(mode=="disabled")contact_control::enabled=false;
            if(mode=="bow")vrin::bowHeld=1;
            if(mode=="throwable")vrin::thrHeld[0]=1;
            assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,mode=="cut"));unchanged(true);
            assert(!fp::contacts::captured.scene&&!service.valid(prior,prior.request));
        }
        assert(!service.read(prior.request.epoch,sampleNs()));
        contact_control::enabled=true;vrin::bowHeld=0;vrin::thrHeld[0]=0;restoreRaw();
        assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));unchanged();
        provideWorld(); // re-enabled settings need fresh native acquisition
    }else if(mode=="null"||mode=="changed"||mode=="prepare"){
        const auto prior=fp::contacts::captured;contact_service::Request request;
        assert(service.begin(sampleNs(),request));auto next=batch(request);
        if(mode=="null")assert(!service.finish(request,sampleNs(),{}));
        else {
            if(mode=="changed")next->status=contact_capture::Status::Changed;
            if(mode=="prepare"){contact_capture::Shape invalid;invalid.id=0;next->shapes.push_back(invalid);}
            assert(service.finish(request,sampleNs(),next));
            if(mode=="prepare")assert(!service.prepare());
        }
        assert(!service.valid(prior,prior.request));
        {HeldServiceLock locked;assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));unchanged();}
    }else if(mode=="basis"){
        const auto prior=fp::contacts::captured;assert(service.valid(prior,prior.request));
        HeldServiceLock locked;
        for(unsigned field=0;field<7;++field){auto snapshot=prior;auto request=prior.request;
            if(field==0)++request.epoch;if(field==1)++request.player;if(field==2)++request.model;
            if(field==3)request.units*=1.1f;if(field==4)request.origin.x+=1;
            if(field==5)--request.time;if(field==6)request.time=0;
            const auto access=service.acquire(request,snapshot);
            assert(access==(field==6?contact_service::Service::Access::Rejected:contact_service::Service::Access::Busy));
            assert(!snapshot.scene&&!service.valid(snapshot,request));
        }
    }else if(mode=="coverage"){
        ((float*)(fp::node+0x150))[12]=150;HeldServiceLock locked;
        assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));unchanged();
    }else if(mode=="pending"||mode=="inflight"){
        contact_service::Request request;assert(service.begin(sampleNs(),request));
        if(mode=="pending")assert(service.finish(request,sampleNs(),batch(request)));
        {HeldServiceLock locked;assert(!service.submit({}));}
        if(mode=="inflight")assert(!service.finish(request,sampleNs(),batch(request)));
        assert(!service.prepare()&&!service.read(request.epoch,sampleNs()));
        auto restored=request;++restored.time;assert(service.submit(restored));
        assert(!service.read(request.epoch,restored.time));
    }else if(mode=="rollback"){
        clockMs=999;HeldServiceLock locked;
        assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));unchanged();
    }else if(mode=="same_busy"){
        provideWorld();restoreRaw();
        assert(fp::applyContact(fp::node,fp::pose,fp::count,1,false));restoreRaw();
        provideWorld();restoreRaw();
        HeldServiceLock locked;
        assert(fp::applyContact(fp::node,fp::pose,fp::count,1,false));
        assert(fp::pose[8*16+12]<raw[8*16+12]-.1f&&vrin::feedback[1].valid);
    }else if(mode=="same_during_solve"||mode=="removed_during_solve"){
        // Prime a second observation so both snapshots see the same stationary
        // wall and known impact speed. Publish the third during the arm solve.
        provideWorld();restoreRaw();
        assert(fp::applyContact(fp::node,fp::pose,fp::count,1,false));restoreRaw();
        if(mode=="same_during_solve")fp::contactTestPublishBeforeCommit=+[](){provideWorld();};
        else fp::contactTestPublishBeforeCommit=+[](){
            auto &s=contact_control::service;contact_service::Request req;
            assert(s.begin(sampleNs(),req)&&s.finish(req,sampleNs(),batch(req))&&s.prepare());
        };
        const bool moved=fp::applyContact(fp::node,fp::pose,fp::count,1,false);
        fp::contactTestPublishBeforeCommit=nullptr;
        if(mode=="same_during_solve"){
            assert(moved&&fp::pose[8*16+12]<raw[8*16+12]-.1f);
            assert(vrin::feedback[1].valid&&vrin::feedback[1].count);
        }else {assert(!moved);unchanged(true);}
    }else if(mode=="revoked_solve"||mode=="revoked_clear"){
        // Revoke after the actual adapter solver, immediately before its actual
        // workspace transaction. Both moved and clear hand-only paths reject.
        if(mode=="revoked_clear")((float*)(fp::node+0x150))[12]=0;
        fp::contactTestRevokeBeforeCommit=true;
        assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));unchanged(true);
        assert(contact_control::stage==11);
    }else if(mode=="replacement"||mode=="moved_replacement"){
        const auto prior=fp::contacts::captured;contact_service::Request request;
        assert(service.begin(sampleNs(),request));auto next=batch(request);
        if(mode=="moved_replacement"){
            contact_capture::Shape wall;wall.id=1;wall.type=3;wall.kind=contact_constraints::Kind::World;
            const float x=1.05f-request.origin.x/request.units;
            wall.terrain={{{x,-3,0},{x,3,0},{x,3,3}},{{x,-3,0},{x,3,3},{x,-3,3}}};
            next->shapes.push_back(std::move(wall));
        }
        assert(service.finish(request,sampleNs(),next)&&service.prepare());
        // The new complete acquisition explicitly has no wall. Neither a busy
        // read nor a later pose commit may bring the old wall back.
        assert(!service.valid(prior,prior.request));
        {HeldServiceLock locked;assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));unchanged();}
        restoreRaw();assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));
        assert(vrin::feedback[0].valid&&vrin::feedback[1].valid);
        assert(!memcmp(fp::pose,raw.data(),raw.size()*sizeof(float)));
    }else if(mode=="publication_inflight"){
        contact_service::Request first,next;assert(service.begin(sampleNs(),first));
        assert(service.finish(first,sampleNs(),batch(first)));testHoldPrepared=true;
        bool accepted=false;std::thread worker([&]{accepted=service.prepare();});
        while(!testPrepared.load())std::this_thread::yield();
        auto request=first;request.time=sampleNs()+1000000;assert(service.submit(request)&&service.begin(request.time,next));
        testReleasePrepared=true;worker.join();assert(accepted);testHoldPrepared=false;
        // Replacing a complete scene revokes its old lease, not the next native
        // query already in flight or the worker's motion-continuity generation.
        assert(service.finish(next,request.time,batch(next))&&service.prepare());
        assert(service.read(next.epoch,request.time));
    }else if(mode=="preparing"){
        contact_service::Request request;assert(service.begin(sampleNs(),request));
        assert(service.finish(request,sampleNs(),batch(request)));testHoldPrepared=true;
        bool accepted=true;std::thread worker([&]{accepted=service.prepare();});
        while(!testPrepared.load())std::this_thread::yield();
        assert(!service.submit({}));auto fresh=request;++fresh.epoch;++fresh.time;
        assert(service.submit(fresh));assert(service.begin(fresh.time,request));
        assert(service.finish(request,fresh.time,batch(request)));
        testReleasePrepared=true;worker.join();assert(!accepted);
        assert(!service.read(fresh.epoch,fresh.time));testHoldPrepared=false;
        assert(service.prepare()&&service.read(fresh.epoch,fresh.time));
    }else assert(false);
    printf("contact contention negative %s: PASS\n",mode.c_str());
#endif
}
