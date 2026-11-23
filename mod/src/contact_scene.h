#pragma once
#include "contact_mesh.h"
#include "contact_round_snapshot.h"
#include "contact_shape_snapshot.h"
#include "contact_motion.h"
#include <memory>

// Owned immutable collision geometry. Native memory is read only by preparation,
// never by the IK query. The engine adapter supplies verified lifetime, owner
// classification, coverage, timestamp and continuity; none are guessed here.
namespace contact_scene {
using namespace contact_geometry;
using Triangle=contact_solid_mesh::Triangle;
enum class Form { Mesh,Ellipsoid,Capsule };
struct Surface {
    uint64_t id=0;Kind kind=Kind::World;Form form=Form::Mesh;
    unsigned parts=3; // bit0 hands, bit1 weapons; own arms must not stop their own hands
    contact_mesh::Mesh mesh;contact_ellipsoid::Ellipsoid ellipsoid;
    std::shared_ptr<contact_shape_snapshot::Snapshot> solidTree;
    V a{},b{};float radius=0;
    // Motion is relative to the fixed scene origin, not camera-relative. The
    // engine adapter must invalidate continuity on a teleport or owner change.
    V velocity{},angularVelocity{},motionCenter{};
    bool moving=false;
    bool bodyHistory=false;uint64_t bodyPreviousTime=0,bodyTime=0;
    V bodyPreviousA{},bodyPreviousB{};float bodyPreviousRadius=0;
    Status sweep(const Sweep &s,Touch &hit)const{
        if(solidTree){
            contact_bsp::Result inside;
            if(contact_bsp::candidate(contact_shape_snapshot::Snapshot::readPlane,solidTree.get(),solidTree->root,
               s.from,s.from,0,inside)!=contact_bsp::ResultCode::Ok||inside.startsInside)return Status::Invalid;
            // A solid mesh contains internal BSP partition faces. They are valid
            // for outside first entry, not for choosing a depenetration direction.
        }
        if(form==Form::Mesh)return mesh.sweep(s.from,s.to,s.radius,hit);
        if(form==Form::Ellipsoid)return ellipsoid.sweep(s.from,s.to,s.radius,hit);
        V from=s.from;
        if(bodyHistory&&s.fromTime&&s.fromTime!=s.toTime){
            if(s.toTime!=bodyTime||s.fromTime!=bodyPreviousTime||
               fabsf(radius-bodyPreviousRadius)>radius*.001f||
               !contact_motion::capsulePoint(bodyPreviousA,bodyPreviousB,a,b,from,from))return Status::Invalid;
        }
        return capsule(from,s.to,s.radius,a,b,radius,hit);
    }
    V pointVelocity(V point)const{return add(velocity,cross(angularVelocity,sub(point,motionCenter)));}
};
struct Scene {
    uint64_t epoch=0,time=0;bool complete=false;
    V origin{},minimum{},maximum{}; // metres, origin is global; bounds are local
    std::vector<std::shared_ptr<const Surface>> surfaces;
    // Optional per-acquisition motion, aligned with surfaces. This stays outside
    // immutable meshes so a cached BVH never retains last frame's velocity.
    std::vector<contact_motion::Sample> motion;
    bool contains(const Sweep &s)const{
        if(!finite(origin)||!finite(minimum)||!finite(maximum)||
           minimum.x>maximum.x||minimum.y>maximum.y||minimum.z>maximum.z||
           !finite(s.from)||!finite(s.to)||!std::isfinite(s.radius)||s.radius<=0||s.radius>.25f||
           (s.part!=Part::Hand&&s.part!=Part::Weapon))return false;
        const V p[]={sub(s.from,origin),sub(s.to,origin)};
        for(auto v:p)if(v.x-s.radius<minimum.x||v.y-s.radius<minimum.y||v.z-s.radius<minimum.z||
                       v.x+s.radius>maximum.x||v.y+s.radius>maximum.y||v.z+s.radius>maximum.z)return false;
        return true;
    }
};
struct QueryContext {const Scene *scene=nullptr;uint64_t epoch=0,time=0;bool hands=false,weapons=false;};
inline bool query(void *opaque,const Sweep *sweeps,unsigned count,Hit *out){
    if(!opaque)return false;
    const auto &ctx=*static_cast<QueryContext*>(opaque);const auto *scene=ctx.scene;
    if(!scene||!scene->complete||scene->epoch!=ctx.epoch||!scene->time||ctx.time<scene->time||
       ctx.time-scene->time>100000000ull||!sweeps||!out||!count||count>contact_constraints::State::capacity||
       (!scene->motion.empty()&&scene->motion.size()!=scene->surfaces.size()))return false;
    for(unsigned i=0;i<count;++i){
        out[i]={};const auto &s=sweeps[i];if(!scene->contains(s))return false;
        const Sweep local{sub(s.from,scene->origin),sub(s.to,scene->origin),s.radius,s.part,s.fromTime,s.toTime};
        for(size_t index=0;index<scene->surfaces.size();++index){const auto &surface=scene->surfaces[index];
            if(!surface||!surface->id||
               (surface->kind!=Kind::World&&surface->kind!=Kind::Player&&surface->kind!=Kind::Living&&surface->kind!=Kind::Other&&surface->kind!=Kind::ActorAttachment)||
               (surface->form!=Form::Mesh&&surface->form!=Form::Ellipsoid&&surface->form!=Form::Capsule)||
               !finite(surface->velocity)||!finite(surface->angularVelocity)||!finite(surface->motionCenter)||surface->parts>3)return false;
            if(!(surface->parts&(s.part==Part::Hand?1u:2u))||!accepts(s.part,surface->kind,ctx.hands,ctx.weapons))continue;
            Touch touch;const auto status=surface->sweep(local,touch);
            if(status==Status::Invalid)return false;
            if(status==Status::Hit&&(!out[i].touching||touch.fraction<out[i].fraction)){
                V velocity=surface->pointVelocity(touch.point);bool known=true;
                if(!scene->motion.empty())known=scene->motion[index].velocity(touch.point,velocity);
                out[i]={true,touch.fraction,add(touch.point,scene->origin),touch.normal,
                        velocity,surface->id,surface->kind,known};
            }
        }
    }
    return true;
}
inline V worldPoint(V p,const float *world,V originNative,float units){
    // Subtract the large map translation before scaling; collision math remains
    // near the player without mutating engine/camera coordinates.
    V out;
    float *v=&out.x;
    for(unsigned i=0;i<3;++i)v[i]=float((double(p.x)*world[i]+double(p.y)*world[4+i]+
        double(p.z)*world[8+i]+double(world[12+i])-(&originNative.x)[i])/units);
    return out;
}
inline bool solid(const contact_shape_snapshot::Snapshot &snapshot,V originNative,float units,Surface &out){
    if(!std::isfinite(units)||units<=0||!finite(originNative)||!snapshot.collider)return false;
    // BSP clipping in native centimeters loses precision on thin polygons;
    // compile in local metres, then carry the triangles through the full affine.
    auto model=snapshot;
    model.minimum=mul(model.minimum,1/units);model.maximum=mul(model.maximum,1/units);
    for(auto &plane:model.planes)plane.distance/=units;
    std::vector<Triangle> triangles;
    struct Sink{std::vector<Triangle> *triangles;const float *world;V origin;float units;};
    Sink sink{&triangles,snapshot.world,originNative,units};
    const auto emit=[](void *p,const Triangle &t){auto &s=*static_cast<Sink*>(p);
        s.triangles->push_back({worldPoint(mul(t.a,s.units),s.world,s.origin,s.units),
            worldPoint(mul(t.b,s.units),s.world,s.origin,s.units),worldPoint(mul(t.c,s.units),s.world,s.origin,s.units)});return true;};
    if(contact_solid_mesh::build(contact_shape_snapshot::Snapshot::readPlane,&model,model.root,
       model.minimum,model.maximum,emit,&sink)!=contact_solid_mesh::BuildResult::Ok||triangles.empty())return false;
    out=contact_scene::Surface();out.id=snapshot.collider;out.form=Form::Mesh;
    if(!out.mesh.build(triangles.data(),unsigned(triangles.size())))return false;
    auto tree=std::make_shared<contact_shape_snapshot::Snapshot>(snapshot);
    const auto *w=snapshot.world;
    const V row[3]={{w[0],w[1],w[2]},{w[4],w[5],w[6]},{w[8],w[9],w[10]}};
    const double det=preciseDot(row[0],cross(row[1],row[2]));if(!std::isfinite(det)||std::fabs(det)<1e-12)return false;
    const V reciprocal[3]={mul(cross(row[1],row[2]),float(1/det)),mul(cross(row[2],row[0]),float(1/det)),mul(cross(row[0],row[1]),float(1/det))};
    const V translation{w[12]-originNative.x,w[13]-originNative.y,w[14]-originNative.z};
    for(auto &plane:tree->planes){
        const V transformed=add(add(mul(reciprocal[0],plane.normal.x),mul(reciprocal[1],plane.normal.y)),mul(reciprocal[2],plane.normal.z));
        const float scale=length(transformed);if(!std::isfinite(scale)||scale<1e-10f)return false;
        plane.distance=float((plane.distance+preciseDot(transformed,translation))/(units*scale));plane.normal=mul(transformed,1/scale);
    }
    out.solidTree=std::move(tree);return true;
}
inline bool round(const contact_round_snapshot::Snapshot &snapshot,V originNative,float units,Surface &out){
    out=contact_scene::Surface();out.id=snapshot.collider;out.form=Form::Ellipsoid;
    return snapshot.collider&&contact_round_snapshot::prepare(snapshot,originNative,units,out.ellipsoid);
}
// A terrain patch is prepared once for a coverage region, not during wrist IK.
// The caller caches it until a resource/LOD/attribute identity or region changes.
inline bool terrain(contact_terrain_snapshot::Read read,void *reader,uintptr_t manager,
                    const contact_terrain_snapshot::Layout &layout,uint32_t flags,
                    uint64_t id,const float world[16],V originNative,float units,
                    int minX,int minY,int maxX,int maxY,Surface &out){
    out=contact_scene::Surface();if(!id||!world||!std::isfinite(units)||units<=0||minX>maxX||minY>maxY||
       minX<-16384||maxX>16383||minY<-32768||maxY>32767||
       uint64_t(maxX-minX+1)*uint64_t(maxY-minY+1)>4096)return false;
    std::vector<Triangle> triangles;
    struct Key{int x,y,lod;unsigned half;};std::vector<Key> seen;
    for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x)for(unsigned half=0;half<2;++half){
        const uint32_t triangleId=uint32_t(uint16_t(y))<<16|uint32_t(x+0x4000)<<1|half;
        contact_terrain_snapshot::Triangle t;
        if(contact_terrain_snapshot::load(read,reader,manager,layout,triangleId,flags,t)!=contact_terrain_snapshot::Status::Ok)return false;
        bool duplicate=false;for(const auto &k:seen)if(k.x==t.gridX&&k.y==t.gridY&&k.lod==t.lod&&k.half==t.half){duplicate=true;break;}
        if(duplicate)continue;seen.push_back({t.gridX,t.gridY,t.lod,t.half});
        triangles.push_back({worldPoint(t.vertex[0],world,originNative,units),worldPoint(t.vertex[1],world,originNative,units),worldPoint(t.vertex[2],world,originNative,units)});
    }
    if(triangles.empty())return false;out.id=id;out.form=Form::Mesh;
    return out.mesh.build(triangles.data(),unsigned(triangles.size()));
}
}
