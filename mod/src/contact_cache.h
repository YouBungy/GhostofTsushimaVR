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
    if(a.id!=b.id||a.owner!=b.owner||a.type!=b.type||a.flags!=b.flags||a.kind!=b.kind||a.sound!=b.sound)return false;
    if(a.type==0){const auto &x=a.solid,&y=b.solid;
        return x.collider==y.collider&&x.shape==y.shape&&x.owner==y.owner&&x.flags==y.flags&&x.root==y.root&&x.sceneryRow==y.sceneryRow&&
            same(x.minimum,y.minimum)&&same(x.maximum,y.maximum)&&!std::memcmp(x.world,y.world,sizeof x.world)&&
            same(x.nodes,y.nodes)&&same(x.planes,y.planes)&&same(x.planeMaterials,y.planeMaterials);
    }
    if(a.type==1||a.type==2){const auto &x=a.round,&y=b.round;
        return x.collider==y.collider&&x.shape==y.shape&&x.owner==y.owner&&x.flags==y.flags&&x.type==y.type&&
            x.sceneryRow==y.sceneryRow&&same(x.center,y.center)&&same(x.axes[0],y.axes[0])&&same(x.axes[1],y.axes[1])&&same(x.axes[2],y.axes[2]);
    }
    return a.type==3&&same(a.terrain,b.terrain);
}
inline bool knownFace(const contact_motion::Sample &m,size_t face){
    return m.known||(m.stationaryFaces&&face<m.stationaryFaces->size()&&(*m.stationaryFaces)[face]);
}
inline contact_motion::Sample terrainMotion(const std::vector<Triangle> &before,const std::vector<Triangle> &now,
                                           contact_scene::WorldChanges *changes=nullptr,const contact_motion::Sample *prior=nullptr){
    contact_motion::Sample result;
    if(changes&&!prior){changes->certifiable=false;changes=nullptr;}
    if(before.empty()||now.empty())return result;
    // Use the same exact face lookup for motion and commit validation. A
    // changed or newly exposed triangle cannot manufacture an impact.
    static_assert(sizeof(Triangle)==9*sizeof(float));
    const auto less=[](const Triangle *a,const Triangle *b){return std::memcmp(a,b,sizeof(Triangle))<0;};
    std::vector<const Triangle*> sorted;sorted.reserve(before.size());
    for(const auto &face:before)sorted.push_back(&face);
    std::sort(sorted.begin(),sorted.end(),less);
    auto matched=std::make_shared<std::vector<unsigned char>>(now.size());
    std::vector<unsigned char> seen(changes?before.size():0);
    size_t count=0;
    for(size_t i=0;i<now.size();++i){
        const auto it=std::lower_bound(sorted.begin(),sorted.end(),&now[i],less);
        const bool found=it!=sorted.end()&&!less(&now[i],*it);
        (*matched)[i]=found;count+=found;
        if(changes){
            if(found){
                const size_t index=size_t(*it-before.data());seen[index]=1;
                if(prior->awaitingSecondSample||!knownFace(*prior,index))changes->include(contact_mesh::bounds(now[i]));
            }else changes->include(contact_mesh::bounds(now[i]));
        }
    }
    if(changes)for(size_t i=0;i<before.size();++i)if(!seen[i])changes->include(contact_mesh::bounds(before[i]));
    if(count==now.size())return contact_motion::Sample::stationary();
    if(count)result.stationaryFaces=std::move(matched);
    return result;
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
    }else if(now.type==3)return terrainMotion(old.terrain,now.terrain);
    else return contact_motion::Sample();
    auto measured=contact_motion::between(a,b,elapsed);
    if((now.type==1||now.type==2) && measured.known && !measured.translates){
        // Native types 1/2 are transformed unit spheres. Turning about a round
        // body's symmetry axis changes its material velocity but not its shape.
        const V displacement=sub(b.origin,a.origin);
        const float dist2=dot(displacement,displacement);
        const float trace=3.f-float(double(elapsed)*1e-9)*(measured.gradient[0].x+
                         measured.gradient[1].y+measured.gradient[2].z);
        if(dist2>1e-10f && dist2<=.45f*.45f && trace>1.0001f){
            // Q = A*A^T is the world-space squared support function. Matching Q
            // confirms size, orientation and location-independent silhouette. A
            // relative turn below 90 degrees excludes discrete principal-axis flips.
            bool invariant=true;
            for(unsigned i=0;i<3;++i)for(unsigned j=i;j<3;++j){
                double x=0,y=0,ii=0,jj=0;
                for(unsigned k=0;k<3;++k){x+=double(a.axis[k][i])*a.axis[k][j];
                    y+=double(b.axis[k][i])*b.axis[k][j];ii+=double(a.axis[k][i])*a.axis[k][i];jj+=double(a.axis[k][j])*a.axis[k][j];}
                if(std::fabs(x-y)>1e-5*std::sqrt(ii*jj))invariant=false;
            }
            if(invariant){measured.translation=displacement;measured.translates=true;}
        }
    }
    return measured;
}
inline size_t bytes(const Shape &s,const Surface &surface){
    size_t n=sizeof(Shape)+sizeof(Surface)+surface.mesh.ownedBytes()+
        s.solid.nodes.capacity()*sizeof(contact_bsp::Node)+s.solid.planes.capacity()*sizeof(contact_bsp::Plane)+
        s.terrain.capacity()*sizeof(Triangle)+s.solid.planeMaterials.capacity()*sizeof(int8_t)+
        surface.facePlanes.capacity()*sizeof(uint16_t);
    if(surface.solidTree)n+=sizeof(contact_shape_snapshot::Snapshot)+
        surface.solidTree->nodes.capacity()*sizeof(contact_bsp::Node)+surface.solidTree->planes.capacity()*sizeof(contact_bsp::Plane)+
        surface.solidTree->planeMaterials.capacity()*sizeof(int8_t);
    return n;
}
using contact_capture::unavailableBounds;
struct Stats{unsigned reused=0,built=0,unavailable=0;size_t ownedBytes=0;};
inline bool sameEvidence(const contact_motion::Sample &a,const contact_motion::Sample &b){
    return a.known==b.known&&a.awaitingSecondSample==b.awaitingSecondSample&&
        !a.translates&&!b.translates&&a.stationaryFaces==b.stationaryFaces&&
        (!a.known||(same(a.origin,b.origin)&&same(a.atOrigin,b.atOrigin)&&same(a.gradient[0],b.gradient[0])&&
                    same(a.gradient[1],b.gradient[1])&&same(a.gradient[2],b.gradient[2])));
}
inline bool changeBounds(const Shape &shape,const contact_motion::Sample &motion,V origin,float units,contact_mesh::Bounds &b){
    if(shape.type==3){
        if(shape.terrain.empty())return false;
        b=contact_mesh::bounds(shape.terrain.front());
        for(size_t i=1;i<shape.terrain.size();++i)b=contact_mesh::merge(b,contact_mesh::bounds(shape.terrain[i]));
    }else if(!unavailableBounds(shape,origin,units,b))return false;
    if(motion.translates)b=contact_mesh::merge(b,{sub(b.minimum,motion.translation),sub(b.maximum,motion.translation)});
    return true;
}
class Cache {
    struct Entry{Shape shape;std::shared_ptr<const Surface> surface;bool local=false;V lo{},hi{};contact_motion::Sample motion;};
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
        auto changes=time?std::make_shared<contact_scene::WorldChanges>():nullptr;
        bool retained[Batch::maxShapes]{};
        size_t nextPrevious=0;
        auto scene=std::make_shared<Scene>();scene->epoch=generation;scene->time=sample;scene->previousWorldSample=time;
        scene->unavailable=batch.terrainHoles;
        stats.unavailable=unsigned(batch.terrainHoles.size());
        scene->origin=mul(batch.originNative,1/batch.units);
        scene->minimum=mul(sub(batch.minimumNative,batch.originNative),1/batch.units);
        scene->maximum=mul(sub(batch.maximumNative,batch.originNative),1/batch.units);
        std::vector<Entry> next;next.reserve(batch.shapes.size());
        std::vector<uint64_t> ids;ids.reserve(batch.shapes.size());
        for(const auto &shape:batch.shapes){
            if(!shape.id){reset();return {};}
            if(std::find(ids.begin(),ids.end(),shape.id)!=ids.end()){reset();return {};}
            ids.push_back(shape.id);
            if(shape.unknownOwner){
                contact_mesh::Bounds box{};
                if(!unavailableBounds(shape,batch.originNative,batch.units,box)){reset();return {};}
                scene->unavailable.push_back(box);++stats.unavailable;continue;
            }
            std::shared_ptr<const Surface> surface;
            Entry *previous=nullptr;
            for(auto &entry:entries)if(shape.id==entry.shape.id){
                previous=&entry;if(same(shape,entry.shape) && (!entry.local ||
                    (batch.minimumNative.x>=entry.lo.x && batch.minimumNative.y>=entry.lo.y && batch.minimumNative.z>=entry.lo.z &&
                     batch.maximumNative.x<=entry.hi.x && batch.maximumNative.y<=entry.hi.y && batch.maximumNative.z<=entry.hi.z)))surface=entry.surface;
                break;
            }
            bool local=surface&&previous->local;
            V lo=local?previous->lo:V{},hi=local?previous->hi:V{};
            if(surface)++stats.reused;
            else {
                ++stats.built;
                // Large native BSPs can take longer than a complete hand sample to tessellate.
                // Build only the reachable region. The artificial clip faces lie beyond the
                // certified coverage, including the entire swept radius.
                if(shape.type==0 && (shape.solid.nodes.size()>48 || (previous&&previous->local))){
                    const V pad{batch.units,batch.units,batch.units};
                    lo=sub(batch.minimumNative,pad);hi=add(batch.maximumNative,pad);
                    const V bounds[2]={sub(lo,pad),add(hi,pad)};
                    auto nearby=std::make_shared<Surface>();
                    if(solid(shape.solid,batch.originNative,batch.units,*nearby,bounds)){
                        nearby->kind=shape.kind;nearby->sound=shape.sound;surface=std::move(nearby);local=true;
                    }
                }
                if(!surface)surface=prepareShape(shape,batch.originNative,batch.units);
            }
            if(!surface){
                contact_mesh::Bounds box{};
                if(!unavailableBounds(shape,batch.originNative,batch.units,box)){reset();return {};}
                scene->unavailable.push_back(box);++stats.unavailable;continue;
            }
            const bool sameTerrain=previous&&shape.type==3&&previous->shape.type==3&&previous->shape.owner==shape.owner&&
                previous->shape.flags==shape.flags&&previous->shape.kind==shape.kind&&sample-time>=1000000ull&&sample-time<=100000000ull;
            auto measured=sameTerrain&&previous->surface!=surface?
                terrainMotion(previous->shape.terrain,shape.terrain,changes.get(),&previous->motion):
                previous?motion(previous->shape,shape,batch.originNative,batch.units,sample-time):contact_motion::Sample::firstObservation();
            if(changes){
                if(previous){
                    const size_t position=size_t(previous-entries.data());
                    retained[position]=true;
                    if(position<nextPrevious)changes->certifiable=false; // preserve native tie order
                    nextPrevious=position+1;
                }
                if(!previous||previous->surface!=surface||!sameEvidence(previous->motion,measured)){
                    if(sameTerrain){
                        if(previous->surface==surface)for(size_t i=0;i<shape.terrain.size();++i)
                            if(previous->motion.awaitingSecondSample||!knownFace(previous->motion,i))
                                changes->include(contact_mesh::bounds(shape.terrain[i]));
                    }else{
                        contact_mesh::Bounds box{},prior{};
                        if(!changeBounds(shape,measured,batch.originNative,batch.units,box))changes->certifiable=false;
                        else if(!previous)changes->include(box);
                        else if(changeBounds(previous->shape,previous->motion,batch.originNative,batch.units,prior))
                            changes->include(contact_mesh::merge(prior,box));
                        else changes->certifiable=false;
                    }
                }
            }
            if(previous && previous->surface==surface){
                // Exact owned geometry was already compared. Carry its buffers
                // to the next cache generation; published scenes own the mesh
                // independently and the new measurement still replaces motion.
                next.push_back(std::move(*previous));
                next.back().motion=measured;
            }else{
                next.push_back({shape,surface,local,lo,hi,measured});
            }
            size_t size=bytes(next.back().shape,*surface);
            if(measured.stationaryFaces)size+=sizeof(*measured.stationaryFaces)+measured.stationaryFaces->capacity();
            if(stats.ownedBytes>budget||size>budget-stats.ownedBytes){reset();return {};}
            stats.ownedBytes+=size;scene->surfaces.push_back(std::move(surface));
            scene->motion.push_back(std::move(measured));
        }
        // Only the current complete acquisition owns cache entries. Disappeared
        // colliders cannot linger and silently reappear in a later scene.
        if(next.empty()&&!scene->unavailable.empty()){reset();return {};}
        if(changes){
            for(size_t i=0;i<entries.size();++i)if(!retained[i]){
                const auto &old=entries[i];
                contact_mesh::Bounds box;
                if(changeBounds(old.shape,old.motion,batch.originNative,batch.units,box))changes->include(box);
                else changes->certifiable=false;
            }
            scene->changes=std::move(changes);
        }
        entries=std::move(next);origin=batch.originNative;units=batch.units;epoch=generation;time=sample;
        scene->complete=true;return scene;
    }
};
}
