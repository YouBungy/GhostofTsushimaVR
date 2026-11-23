#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

// Synchronous native segment-query boundary. All buffers belong to the caller;
// this deliberately does NOT use the engine's asynchronous request API.
// Executable contract: query 593CF0, manager 1EDDCC0, native hit stride 128.
// Real-scene repeat/reject controls established this layout and callback polarity.
// Native positions use game units; conversion to metres belongs to the consumer.
namespace segment_query {
using Byte=unsigned char;
struct alignas(16) Ray { float from[4]{},to[4]{}; };
struct alignas(16) NativeHit {
    float point[4],normal[4],fraction;std::uint32_t reserved24;
    std::uintptr_t collider;std::uint64_t primitive,reserved38;
    float exitPoint[4],exitNormal[4],exitFraction;std::uint32_t reserved64;
    std::uintptr_t exitCollider;std::uint64_t exitPrimitive;NativeHit *next;
};
static_assert(sizeof(void*)==8 && sizeof(Ray)==32 && sizeof(NativeHit)==128);
static_assert(offsetof(NativeHit,collider)==0x28 && offsetof(NativeHit,next)==0x78);
using FilterFn=bool (*)(void *,const void *);
struct Filter { FilterFn accepts=nullptr;void *context=nullptr; };
using Function=int (*)(void *,unsigned,unsigned,const Ray *,const Filter *,NativeHit **,unsigned,NativeHit *);
struct Hit {
    bool touching=false;float point[3]{},normal[3]{},fraction=1;
    std::uintptr_t collider=0;
};
enum class Status { Ok,InvalidInput,NativeFailure,InvalidResult,CapacityExceeded };
struct Scratch {
    static constexpr unsigned maxRays=64,capacity=128;
    alignas(16) NativeHit storage[capacity]{};
    NativeHit *heads[maxRays]{};
};
inline bool finite3(const float *v) {return std::isfinite(v[0])&&std::isfinite(v[1])&&std::isfinite(v[2]);}
inline bool owns(const NativeHit *p,const Scratch &scratch) {
    const auto a=(std::uintptr_t)p,b=(std::uintptr_t)scratch.storage;
    return p && a>=b && a-b<sizeof scratch.storage && (a-b)%sizeof(NativeHit)==0;
}
inline Status closest(Function query,void *manager,const Ray *rays,unsigned count,
                      const Filter &filter,Scratch &scratch,Hit *out) {
    // Clear partial outputs on every failure. A failed query is distinct from a
    // successful miss; the solver must reset rather than retain stale contacts.
    if(out && count<=Scratch::maxRays)for(unsigned i=0;i<count;++i)out[i]={};
    if(!query||!manager||!rays||!out||!filter.accepts||!count||count>Scratch::maxRays)return Status::InvalidInput;
    for(unsigned i=0;i<count;++i) {
        if(!finite3(rays[i].from)||!finite3(rays[i].to)||rays[i].from[3]!=0||rays[i].to[3]!=0)
            return Status::InvalidInput;
    }
    std::memset(scratch.heads,0,count*sizeof scratch.heads[0]);
    const int n=query(manager,0,count,rays,&filter,scratch.heads,Scratch::capacity,scratch.storage);
    if(n<0||n>(int)Scratch::capacity)return Status::NativeFailure;
    unsigned found=0;bool used[Scratch::capacity]{};
    for(unsigned i=0;i<count;++i) {
        const auto p=scratch.heads[i];if(!p)continue;
        if(!owns(p,scratch))return Status::InvalidResult;
        const auto index=(std::uintptr_t(p)-std::uintptr_t(scratch.storage))/sizeof(NativeHit);
        // flags=0 is the nearest-hit path, with one result per ray. Refuse
        // aliasing, linked-all-hit output or malformed normals before consumers.
        const float q=p->normal[0]*p->normal[0]+p->normal[1]*p->normal[1]+p->normal[2]*p->normal[2];
        if(used[index]||p->next||!p->collider||!finite3(p->point)||!finite3(p->normal)||
           !(q>.98f&&q<1.02f)||!std::isfinite(p->fraction)||p->fraction<0||p->fraction>1)
            return Status::InvalidResult;
        used[index]=true;++found;
    }
    if(found!=(unsigned)n)return Status::InvalidResult;
    for(unsigned i=0;i<count;++i)if(const auto p=scratch.heads[i]) {
        auto &h=out[i];h.touching=true;h.fraction=p->fraction;h.collider=p->collider;
        std::memcpy(h.point,p->point,sizeof h.point);std::memcpy(h.normal,p->normal,sizeof h.normal);
    }
    return Status::Ok;
}

// Native 596350 invokes the filter on candidate collider records BEFORE adding
// them to its narrow-phase list (5967F8..59683B). Rejecting every candidate while
// collecting identities therefore performs no native shape/triangle intersection.
// A diagonal segment supplies the desired AABB to that existing broad-phase path.
// This is only candidate enumeration, NEVER a sphere hit. The caller still needs
// exact volume-vs-shape tests and the native solid/living/self classification.
struct Candidates {
    static constexpr unsigned capacity=256;
    std::uintptr_t collider[capacity]{};unsigned count=0;bool overflow=false,invalid=false;
    void reset(){count=0;overflow=invalid=false;}
    static bool collect(void *context,const void *shape){
        auto &out=*static_cast<Candidates*>(context);const auto id=(std::uintptr_t)shape;
        if(!id){out.invalid=true;return false;}
        for(unsigned i=0;i<out.count;++i)if(out.collider[i]==id)return false;
        if(out.count==capacity){out.overflow=true;return false;}
        out.collider[out.count++]=id;return false;
    }
};
inline Status candidates(Function query,void *manager,const float *minimum,const float *maximum,
                         Scratch &scratch,Candidates &out){
    out.reset();
    if(!minimum||!maximum||!finite3(minimum)||!finite3(maximum))return Status::InvalidInput;
    Ray diagonal{};
    for(unsigned a=0;a<3;++a){
        if(minimum[a]>maximum[a])return Status::InvalidInput;
        diagonal.from[a]=minimum[a];diagonal.to[a]=maximum[a];
    }
    Candidates local;Hit hit;
    const auto status=closest(query,manager,&diagonal,1,{Candidates::collect,&local},scratch,&hit);
    if(status!=Status::Ok)return status;
    if(local.invalid||hit.touching)return Status::InvalidResult;
    if(local.overflow)return Status::CapacityExceeded;
    out=local;return Status::Ok;
}
}
