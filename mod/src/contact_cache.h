#pragma once
#include "contact_capture.h"

// Worker-owned geometry cache. Reuse requires exact owned geometry, transform,
// owner, classification and coordinate-basis equality, not a pointer or hash
// alone. Published scenes keep immutable surfaces alive across replacement.
// Motion belongs to each acquisition; it never mutates a retained BVH or
// extrapolates geometry into an unobserved physics tick.
namespace contact_cache {
using namespace contact_capture;
template<class T>inline bool same(const std::vector<T> &a,const std::vector<T> &b){
    return a.size()==b.size()&&(a.empty()||std::memcmp(a.data(),b.data(),a.size()*sizeof(T))==0);
}
inline bool same(V a,V b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
inline bool same(const Shape &a,const Shape &b){
    if(a.id!=b.id||a.owner!=b.owner||a.type!=b.type||a.flags!=b.flags||a.kind!=b.kind)return false;
    if(a.type==0){const auto &x=a.solid,&y=b.solid;
        return x.collider==y.collider&&x.shape==y.shape&&x.owner==y.owner&&x.flags==y.flags&&x.root==y.root&&
            same(x.minimum,y.minimum)&&same(x.maximum,y.maximum)&&!std::memcmp(x.world,y.world,sizeof x.world)&&
            same(x.nodes,y.nodes)&&same(x.planes,y.planes);
    }
    if(a.type==1||a.type==2){const auto &x=a.round,&y=b.round;
        return x.collider==y.collider&&x.shape==y.shape&&x.owner==y.owner&&x.flags==y.flags&&x.type==y.type&&
            same(x.center,y.center)&&same(x.axes[0],y.axes[0])&&same(x.axes[1],y.axes[1])&&same(x.axes[2],y.axes[2]);
    }
    return a.type==3&&same(a.terrain,b.terrain);
}
inline contact_motion::Sample motion(const Shape &old,const Shape &now,V origin,float units,uint64_t elapsed){
    if(elapsed<1000000ull||elapsed>100000000ull||old.id!=now.id||old.owner!=now.owner||
       old.type!=now.type||old.flags!=now.flags||old.kind!=now.kind)return contact_motion::Sample();
    if(same(old,now))return contact_motion::Sample::stationary();
    contact_motion::Frame a,b;
    if(now.type==0){
        const auto &x=old.solid,&y=now.solid;
        if(x.collider!=y.collider||x.shape!=y.shape||x.owner!=y.owner||x.flags!=y.flags||x.root!=y.root||
           !same(x.minimum,y.minimum)||!same(x.maximum,y.maximum)||!same(x.nodes,y.nodes)||!same(x.planes,y.planes))return contact_motion::Sample();
        a.origin=mul(sub({x.world[12],x.world[13],x.world[14]},origin),1/units);
        b.origin=mul(sub({y.world[12],y.world[13],y.world[14]},origin),1/units);
        for(unsigned i=0;i<3;++i){
            a.axis[i]={x.world[4*i],x.world[4*i+1],x.world[4*i+2]};
            b.axis[i]={y.world[4*i],y.world[4*i+1],y.world[4*i+2]};
        }
    }else if(now.type==1||now.type==2){
        const auto &x=old.round,&y=now.round;
        if(x.collider!=y.collider||x.shape!=y.shape||x.owner!=y.owner||x.flags!=y.flags||x.type!=y.type)return contact_motion::Sample();
        a.origin=mul(sub(x.center,origin),1/units);b.origin=mul(sub(y.center,origin),1/units);
        for(unsigned i=0;i<3;++i){a.axis[i]=mul(x.axes[i],1/units);b.axis[i]=mul(y.axes[i],1/units);}
    }else return contact_motion::Sample(); // changed terrain/LOD is not a moving rigid obstacle
    return contact_motion::between(a,b,elapsed);
}
inline size_t bytes(const Shape &s,const Surface &surface){
    size_t n=sizeof(Shape)+sizeof(Surface)+surface.mesh.ownedBytes()+
        s.solid.nodes.capacity()*sizeof(contact_bsp::Node)+s.solid.planes.capacity()*sizeof(contact_bsp::Plane)+
        s.terrain.capacity()*sizeof(Triangle);
    if(surface.solidTree)n+=sizeof(contact_shape_snapshot::Snapshot)+
        surface.solidTree->nodes.capacity()*sizeof(contact_bsp::Node)+surface.solidTree->planes.capacity()*sizeof(contact_bsp::Plane);
    return n;
}
struct Stats{unsigned reused=0,built=0;size_t ownedBytes=0;};
class Cache {
    struct Entry{Shape shape;std::shared_ptr<const Surface> surface;};
    std::vector<Entry> entries;
    V origin{};float units=0;uint64_t epoch=0,time=0;
public:
    static constexpr size_t defaultBudget=16*1024*1024;
    Stats stats{};
    void reset(){entries.clear();origin={};units=0;epoch=time=0;stats={};}
    std::shared_ptr<const Scene> prepare(const Batch &batch,uint64_t generation,uint64_t sample,
                                         size_t budget=defaultBudget){
        stats={};
        if(!batch.complete||batch.status!=contact_capture::Status::Ok||!generation||!sample||batch.shapes.size()>Batch::maxShapes||
           !std::isfinite(batch.units)||batch.units<=0||!finite(batch.originNative)||
           !finite(batch.minimumNative)||!finite(batch.maximumNative)||
           batch.minimumNative.x>batch.maximumNative.x||batch.minimumNative.y>batch.maximumNative.y||batch.minimumNative.z>batch.maximumNative.z){reset();return {};}
        if(generation!=epoch||sample<time||sample-time>100000000ull||units!=batch.units||!same(origin,batch.originNative))reset();
        auto scene=std::make_shared<Scene>();scene->epoch=generation;scene->time=sample;
        scene->origin=mul(batch.originNative,1/batch.units);
        scene->minimum=mul(sub(batch.minimumNative,batch.originNative),1/batch.units);
        scene->maximum=mul(sub(batch.maximumNative,batch.originNative),1/batch.units);
        std::vector<Entry> next;next.reserve(batch.shapes.size());
        for(const auto &shape:batch.shapes){
            if(!shape.id){reset();return {};}
            for(const auto &entry:next)if(entry.shape.id==shape.id){reset();return {};}
            std::shared_ptr<const Surface> surface;
            const Entry *previous=nullptr;
            for(const auto &entry:entries)if(shape.id==entry.shape.id){
                previous=&entry;if(same(shape,entry.shape))surface=entry.surface;break;
            }
            if(surface)++stats.reused;
            else {surface=prepareShape(shape,batch.originNative,batch.units);++stats.built;}
            if(!surface){reset();return {};}
            next.push_back({shape,surface});const size_t size=bytes(next.back().shape,*surface);
            if(stats.ownedBytes>budget||size>budget-stats.ownedBytes){reset();return {};}
            stats.ownedBytes+=size;scene->surfaces.push_back(std::move(surface));
            scene->motion.push_back(previous?motion(previous->shape,shape,batch.originNative,batch.units,sample-time):contact_motion::Sample{});
        }
        // Only the current complete acquisition owns cache entries. Disappeared
        // colliders cannot linger and silently reappear in a later scene.
        entries=std::move(next);origin=batch.originNative;units=batch.units;epoch=generation;time=sample;
        scene->complete=true;return scene;
    }
};
}
