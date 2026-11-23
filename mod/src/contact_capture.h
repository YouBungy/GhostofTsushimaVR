#pragma once
#include "contact_scene.h"
#include "segment_query.h"

// Acquire only from a native query's candidate callback. Nothing retained here
// dereferences the engine after that callback: geometry preparation and IK use
// owned values. This does not itself authorize querying from an arbitrary thread.
namespace contact_capture {
using namespace contact_scene;
using Read=contact_shape_snapshot::Read;
enum class Status { Ok,Unavailable,Unsupported,Changed,Invalid,Capacity };
using Classify=bool(*)(void*,uintptr_t,Kind&);
struct Source {
    Read read=nullptr;void *context=nullptr;
    Classify classify=nullptr;void *classification=nullptr;
    uintptr_t terrain=0;contact_terrain_snapshot::Layout layout{};
    uint32_t solidMask=0; // supplied by the verified native query filter
};
struct Shape {
    uintptr_t id=0,owner=0;uint32_t type=0,flags=0;Kind kind=Kind::Other;
    contact_shape_snapshot::Snapshot solid;
    contact_round_snapshot::Snapshot round;
    std::vector<Triangle> terrain; // already transformed, relative to origin
};
inline std::shared_ptr<const Surface> prepareShape(const Shape &s,V originNative,float units){
    auto surface=std::make_shared<Surface>();bool ok=false;
    if(s.type==0)ok=solid(s.solid,originNative,units,*surface);
    else if(s.type==1||s.type==2)ok=round(s.round,originNative,units,*surface);
    else if(s.type==3&&!s.terrain.empty()){surface->id=s.id;ok=surface->mesh.build(s.terrain.data(),unsigned(s.terrain.size()));}
    if(!ok||surface->id!=s.id)return {};surface->kind=s.kind;return surface;
}
struct Batch {
    static constexpr unsigned maxShapes=128,maxCells=1024;
    static constexpr size_t maxBytes=4*1024*1024;
    Source source{};V originNative{},minimumNative{},maximumNative{};float units=100;
    std::vector<Shape> shapes;
    uintptr_t seen[256]{};unsigned seenCount=0,ignored=0;
    size_t bytes=0;Status status=Status::Ok;
    bool complete=false;
    bool read(uintptr_t address,void *out,size_t size){
        if(status!=Status::Ok)return false;
        if(size>maxBytes-bytes){status=Status::Capacity;return false;}bytes+=size;
        if(!source.read||!source.read(source.context,address,out,size)){status=Status::Unavailable;return false;}
        return true;
    }
    static bool copy(void *p,uintptr_t address,void *out,size_t size){return static_cast<Batch*>(p)->read(address,out,size);}
    bool collect(uintptr_t id){
        if(status!=Status::Ok)return false;
        if(!contact_shape_snapshot::pointer(id)){status=Status::Invalid;return false;}
        for(unsigned i=0;i<seenCount;++i)if(seen[i]==id)return false;
        if(seenCount==256){status=Status::Capacity;return false;}seen[seenCount++]=id;
        unsigned char collider[0x28],header[0xb0];
        if(!read(id,collider,sizeof collider))return false;
        using contact_shape_snapshot::field;
        const auto shape=field<uintptr_t>(collider,0);
        if(!contact_shape_snapshot::pointer(shape)||!read(shape,header,sizeof header)){
            if(status==Status::Ok)status=Status::Invalid;return false;
        }
        Shape s;s.id=id;s.flags=field<uint32_t>(header,0x68);s.type=field<uint32_t>(header,0xa4)>>28;
        if((s.flags&source.solidMask)==0){++ignored;return false;}
        if(shapes.size()==maxShapes){status=Status::Capacity;return false;}
        const auto binding=field<uintptr_t>(collider,0x10);
        if(binding&&!read(binding+0x10,&s.owner,sizeof s.owner))return false;
        if(!source.classify||!source.classify(source.classification,s.owner,s.kind)){status=Status::Invalid;return false;}
        // Another actor's attached weapon is outside this feature. Do not even
        // prepare it: an unsupported weapon shape must not disable world
        // collision, nor acquire a new physical block/impact-haptic response.
        if(s.kind==Kind::ActorAttachment){++ignored;return false;}
        if(s.type==0){
            const auto result=contact_shape_snapshot::load(copy,this,id,s.solid);
            if(result!=contact_shape_snapshot::Status::Ok){
                if(status==Status::Ok)status=result==contact_shape_snapshot::Status::Changed?Status::Changed:Status::Invalid;
                return false;
            }
        }else if(s.type==1||s.type==2){
            const auto result=contact_round_snapshot::load(copy,this,id,s.round);
            if(result!=contact_terrain_snapshot::Status::Ok){
                if(status==Status::Ok)status=result==contact_terrain_snapshot::Status::Changed?Status::Changed:Status::Invalid;
                return false;
            }
        }else if(s.type==3){
            float world[16],local[12]{},worldCheck[16],localCheck[12];
            const auto wp=field<uintptr_t>(collider,0x18),lp=field<uintptr_t>(collider,8);
            if(!read(wp,world,sizeof world)||(lp&&!read(lp,local,sizeof local)))return false;
            std::memcpy(worldCheck,world,sizeof world);std::memcpy(localCheck,local,sizeof local);
            for(float v:world)if(!std::isfinite(v)){status=Status::Invalid;return false;}
            for(float v:local)if(!std::isfinite(v)){status=Status::Invalid;return false;}
            if(std::fabs(world[3])+std::fabs(world[7])+std::fabs(world[11])+std::fabs(world[15]-1)>1e-4f){status=Status::Invalid;return false;}
            if(lp)for(unsigned row=0;row<4;++row)for(unsigned axis=0;axis<3;++axis){
                double v=row==3?worldCheck[12+axis]:0;
                for(unsigned k=0;k<3;++k)v+=double(local[row*3+k])*worldCheck[k*4+axis];
                world[row*4+axis]=float(v);
            }
            for(float v:world)if(!std::isfinite(v)){status=Status::Invalid;return false;}
            const V rows[3]={{world[0],world[1],world[2]},{world[4],world[5],world[6]},{world[8],world[9],world[10]}};
            const double determinant=preciseDot(rows[0],cross(rows[1],rows[2]));
            if(!std::isfinite(determinant)||std::fabs(determinant)<1e-10){status=Status::Invalid;return false;}
            const V inverse[3]={mul(cross(rows[1],rows[2]),float(1/determinant)),mul(cross(rows[2],rows[0]),float(1/determinant)),mul(cross(rows[0],rows[1]),float(1/determinant))};
            double lo[2]={1e30,1e30},hi[2]={-1e30,-1e30};
            for(unsigned corner=0;corner<8;++corner){
                V p{corner&1?maximumNative.x:minimumNative.x,corner&2?maximumNative.y:minimumNative.y,corner&4?maximumNative.z:minimumNative.z};
                p=sub(p,{world[12],world[13],world[14]});
                for(unsigned a=0;a<2;++a){const double v=preciseDot(p,inverse[a])/39.0625;lo[a]=std::min(lo[a],v);hi[a]=std::max(hi[a],v);}
            }
            for(unsigned a=0;a<2;++a)if(!std::isfinite(lo[a])||!std::isfinite(hi[a])||lo[a]>hi[a]){status=Status::Invalid;return false;}
            if(lo[0]<-16384||hi[0]>=16384||lo[1]<-32768||hi[1]>=32768){status=Status::Invalid;return false;}
            const int x0=int(std::floor(lo[0])),x1=int(std::floor(hi[0])),y0=int(std::floor(lo[1])),y1=int(std::floor(hi[1]));
            if(uint64_t(x1-x0+1)*uint64_t(y1-y0+1)>maxCells){status=Status::Capacity;return false;}
            struct Key{int x,y,lod;unsigned half;};std::vector<Key> keys;
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)for(unsigned half=0;half<2;++half){
                contact_terrain_snapshot::Triangle t;
                const uint32_t triangle=uint32_t(uint16_t(y))<<16|uint32_t(x+0x4000)<<1|half;
                const auto result=contact_terrain_snapshot::load(copy,this,source.terrain,source.layout,triangle,s.flags,t);
                if(result!=contact_terrain_snapshot::Status::Ok){if(status==Status::Ok)status=result==contact_terrain_snapshot::Status::Changed?Status::Changed:Status::Unavailable;return false;}
                bool duplicate=false;for(const auto &k:keys)if(k.x==t.gridX&&k.y==t.gridY&&k.lod==t.lod&&k.half==t.half){duplicate=true;break;}
                if(duplicate)continue;keys.push_back({t.gridX,t.gridY,t.lod,t.half});
                s.terrain.push_back({worldPoint(t.vertex[0],world,originNative,units),worldPoint(t.vertex[1],world,originNative,units),worldPoint(t.vertex[2],world,originNative,units)});
            }
            float w2[16],l2[12];
            if(!read(wp,w2,sizeof w2)||(lp&&!read(lp,l2,sizeof l2)))return false;
            if(std::memcmp(worldCheck,w2,sizeof w2)||(lp&&std::memcmp(localCheck,l2,sizeof l2))){status=Status::Changed;return false;}
        }else{status=Status::Unsupported;return false;}
        // Classification, collider identity and transform must belong to the same
        // callback sample. Snapshot readers additionally verify their own data.
        unsigned char c2[sizeof collider],h2[sizeof header];uintptr_t owner2=0;
        if(!read(id,c2,sizeof c2)||!read(shape,h2,sizeof h2)||(binding&&!read(binding+0x10,&owner2,sizeof owner2)))return false;
        if(std::memcmp(collider,c2,sizeof c2)||std::memcmp(header,h2,sizeof h2)||s.owner!=owner2){status=Status::Changed;return false;}
        // An attachment can keep the same direct owner pointer while its parent
        // changes, or its character dies during a larger geometry snapshot.
        Kind finalKind=Kind::Other;
        if(!source.classify(source.classification,owner2,finalKind)||finalKind!=s.kind){status=Status::Changed;return false;}
        shapes.push_back(std::move(s));return false; // ALWAYS reject: enumeration only
    }
    static bool callback(void *p,const void *collider){return static_cast<Batch*>(p)->collect(uintptr_t(collider));}
    Status acquire(segment_query::Function query,void *manager,segment_query::Scratch &scratch){
        shapes.clear();seenCount=ignored=0;bytes=0;status=Status::Ok;complete=false;
        if(!source.solidMask||!source.read||!source.classify||!finite(originNative)||!finite(minimumNative)||!finite(maximumNative)||!std::isfinite(units)||units<=0){return status=Status::Invalid;}
        segment_query::Ray diagonal{};
        for(unsigned a=0;a<3;++a){if((&minimumNative.x)[a]>(&maximumNative.x)[a])return status=Status::Invalid;
            diagonal.from[a]=(&minimumNative.x)[a];diagonal.to[a]=(&maximumNative.x)[a];}
        segment_query::Hit hit;
        const auto result=segment_query::closest(query,manager,&diagonal,1,{callback,this},scratch,&hit);
        if(status==Status::Ok&&(result!=segment_query::Status::Ok||hit.touching))status=Status::Invalid;
        complete=status==Status::Ok;return status;
    }
    // No engine reads are permitted here. Cache the result by owned geometry and
    // coverage at the runtime boundary; never rebuild BSP meshes per eye/hand.
    std::shared_ptr<Scene> prepare(uint64_t epoch,uint64_t time)const{
        if(!complete||status!=Status::Ok||!epoch||!time)return {};
        auto scene=std::make_shared<Scene>();scene->epoch=epoch;scene->time=time;
        scene->origin=mul(originNative,1/units);scene->minimum=mul(sub(minimumNative,originNative),1/units);scene->maximum=mul(sub(maximumNative,originNative),1/units);
        for(const auto &s:shapes){auto surface=prepareShape(s,originNative,units);
            if(!surface)return {};scene->surfaces.push_back(std::move(surface));scene->motion.emplace_back();
        }
        scene->complete=true;return scene;
    }
};
}
