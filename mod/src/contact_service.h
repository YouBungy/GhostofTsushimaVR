#pragma once
#include "contact_cache.h"
#include "contact_runtime.h"
#include <atomic>

// Three boundaries: the body job asks for coverage, the verified native physics
// phase copies geometry, and a worker prepares owned geometry. The body never
// invokes the engine query and never waits for a mesh build. One pending copy
// bounds the queue; a late result from an old rig/load cannot become current.
namespace contact_service {
using contact_constraints::V;
using contact_constraints::finite;
using contact_constraints::sub;
struct Request {
    uint64_t epoch=0,time=0,serial=0;
    uintptr_t player=0,model=0;
    float units=0;
    V origin{},minimum{},maximum{}; // native coordinates, same origin for this epoch
    bool valid()const{
        if(!epoch||!time||!player||!model||!std::isfinite(units)||units<=0||
           !finite(origin)||!finite(minimum)||!finite(maximum))return false;
        const V extent=sub(maximum,minimum);
        return extent.x>0&&extent.y>0&&extent.z>0&&
            extent.x/units<=12&&extent.y/units<=12&&extent.z/units<=12;
    }
};
class Service {
    struct Copy {Request request;uint64_t time=0,revision=0;std::shared_ptr<contact_capture::Batch> batch;};
    std::mutex lock,workerLock;
    Request latest{},claimed{},lastBasis{};
    Copy pending{};
    bool busy=false,available=false;
    uint64_t serial=0,lastEpoch=0,lastSubmitted=0,lastTaken=0,published=0,minimumSerial=0;
    // A pose job must be able to revoke an old scene even when the capture
    // worker owns lock. This is a validity token, never a geometry timestamp.
    std::atomic<uint64_t> revision{1};
    std::atomic<uint64_t> publication{0};
    uint64_t latestRevision=1,claimedRevision=0,sceneRevision=0,cacheRevision=0;
    static_assert(std::atomic<uint64_t>::is_always_lock_free,"contact invalidation must not wait");
    contact_cache::Cache cache;
    contact_runtime::Exchange exchange;
    static bool same(V a,V b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
    static bool basis(const Request &a,const Request &b){
        return a.epoch==b.epoch&&a.player==b.player&&a.model==b.model&&a.units==b.units&&same(a.origin,b.origin);
    }
    void synchronize(){
        const auto current=revision.load(std::memory_order_acquire);
        if(current==latestRevision)return;
        latestRevision=current;latest={};pending={};available=false;minimumSerial=serial+1;
    }
    void invalidateLocked(){revision.fetch_add(1,std::memory_order_acq_rel);synchronize();}
    bool submitLocked(Request request){
        synchronize();
        if(request.epoch<lastEpoch||(request.epoch==lastEpoch&&request.time<lastSubmitted))return false;
        // A different owner, units or fixed origin requires an explicit new
        // epoch. Refuse a torn producer instead of reusing its old correction.
        if(lastBasis.valid()&&request.epoch==lastBasis.epoch&&!basis(request,lastBasis)){
            invalidateLocked();return false;
        }
        if(request.epoch!=lastEpoch)invalidateLocked();
        lastEpoch=request.epoch;lastSubmitted=request.time;request.serial=++serial;
        latest=lastBasis=request;return true;
    }
    std::shared_ptr<const contact_scene::Scene> readLocked(uint64_t epoch,uint64_t now){
        synchronize();
        if(!available||!latest.valid()||latest.epoch!=epoch||now<latest.time||
           now-latest.time>100000000ull||sceneRevision!=latestRevision)return {};
        return exchange.read(epoch,now);
    }
public:
    struct Snapshot {
        std::shared_ptr<const contact_scene::Scene> scene;
        Request request{};uint64_t revision=0,publication=0;
    };
    enum class Access {Rejected,Busy,Missing,Ready};
    bool valid(const Snapshot &snapshot,const Request &request)const{
        const auto &scene=snapshot.scene;
        return request.valid()&&scene&&scene->complete&&scene->epoch==request.epoch&&
            scene->time&&request.time>=scene->time&&request.time>=snapshot.request.time&&
            request.time-scene->time<=100000000ull&&
            basis(snapshot.request,request)&&snapshot.revision&&
            snapshot.revision==revision.load(std::memory_order_acquire)&&snapshot.publication&&
            snapshot.publication==publication.load(std::memory_order_acquire);
    }
    bool submit(Request request){
        if(!request.valid()){
            // Disable/cut is immediate; an in-flight copy cannot republish the
            // old generation even if this try-lock cannot clear its queue yet.
            revision.fetch_add(1,std::memory_order_acq_rel);
            std::unique_lock<std::mutex> guard(lock,std::try_to_lock);
            if(guard.owns_lock())synchronize();return false;
        }
        std::unique_lock<std::mutex> guard(lock,std::try_to_lock);if(!guard.owns_lock())return false;
        return submitLocked(request);
    }
    Access acquire(Request request,Snapshot &snapshot){
        if(!request.valid()){submit(request);snapshot={};return Access::Rejected;}
        std::unique_lock<std::mutex> guard(lock,std::try_to_lock);
        if(!guard.owns_lock()){
            // Only lock contention can reuse the last complete owned scene.
            // Coverage remains a per-sweep Scene::query check in the resolver.
            if(!valid(snapshot,request))snapshot={};
            return Access::Busy;
        }
        if(!submitLocked(request)){snapshot={};return Access::Rejected;}
        auto scene=readLocked(request.epoch,request.time);
        if(!scene){snapshot={};return Access::Missing;}
        snapshot={std::move(scene),request,sceneRevision,publication.load(std::memory_order_acquire)};
        if(!valid(snapshot,request)){snapshot={};return Access::Missing;}
        return Access::Ready;
    }
    bool begin(uint64_t now,Request &request){
        request={};std::unique_lock<std::mutex> guard(lock,std::try_to_lock);
        if(!guard.owns_lock())return false;synchronize();
        if(busy||pending.batch||!latest.valid()||latest.serial==lastTaken||
           now<latest.time||now-latest.time>100000000ull)return false;
        busy=true;claimed=latest;claimedRevision=latestRevision;lastTaken=latest.serial;request=claimed;return true;
    }
    bool finish(const Request &request,uint64_t now,std::shared_ptr<contact_capture::Batch> batch){
        std::lock_guard<std::mutex> guard(lock);
        if(!busy||claimed.serial!=request.serial||!basis(claimed,request))return false;
        const auto captureRevision=claimedRevision;busy=false;claimed={};claimedRevision=0;synchronize();
        if(!latest.valid()||request.serial<minimumSerial||!basis(request,latest)||
           captureRevision!=latestRevision)return false;
        if(now<request.time||now-request.time>100000000ull||!batch){invalidateLocked();return false;}
        // Even an unsuccessful acquisition is published as invalid, so the
        // reader cannot keep colliding with a disappeared/partially copied world.
        if(batch->units!=request.units||!same(batch->originNative,request.origin)||
           !same(batch->minimumNative,request.minimum)||!same(batch->maximumNative,request.maximum)){
            batch->complete=false;batch->status=contact_capture::Status::Changed;
        }
        batch->source={}; // no reader, manager or stack context survives this boundary
        if(!batch->complete||batch->status!=contact_capture::Status::Ok){
            published=request.serial;invalidateLocked();return true;
        }
        pending={request,now,captureRevision,std::move(batch)};return true;
    }
    bool prepare(){
        std::unique_lock<std::mutex> worker(workerLock,std::try_to_lock);if(!worker.owns_lock())return false;
        Copy copy;
        {std::lock_guard<std::mutex> guard(lock);synchronize();if(!pending.batch)return false;copy=std::move(pending);pending={};}
        if(cacheRevision!=copy.revision){cache.reset();cacheRevision=copy.revision;}
        auto scene=cache.prepare(*copy.batch,copy.request.epoch,copy.time);
        std::lock_guard<std::mutex> guard(lock);synchronize();
        if(!latest.valid()||!basis(copy.request,latest)||copy.request.serial<published||
           copy.request.serial<minimumSerial||copy.revision!=latestRevision)return false;
        published=copy.request.serial;
        available=exchange.publish(copy.request.epoch,copy.time,std::move(scene));
        if(!available){invalidateLocked();return false;}
        // A newer complete scene can remove a collider too. Do not let a busy
        // reader revive the prior geometry after that replacement is known.
        sceneRevision=copy.revision;publication.fetch_add(1,std::memory_order_acq_rel);return true;
    }
    std::shared_ptr<const contact_scene::Scene> read(uint64_t epoch,uint64_t now){
        std::unique_lock<std::mutex> guard(lock,std::try_to_lock);
        if(!guard.owns_lock())return {};return readLocked(epoch,now);
    }
};
}
