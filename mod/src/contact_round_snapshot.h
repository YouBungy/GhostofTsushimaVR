#pragma once
#include "contact_terrain_snapshot.h"
#include "contact_ellipsoid.h"

// Native shape types 1/2: 9E1150 constructs a transformed unit sphere. Type 2
// stores FOUR POINTS (three axis endpoints, then center), not an affine matrix.
namespace contact_round_snapshot {
using namespace contact_terrain_snapshot;
struct Snapshot {
    uintptr_t collider=0,shape=0,owner=0;uint32_t flags=0,type=0;
    V center{},axes[3]{}; // native units, before world-origin rebasing
    int sceneryRow=-1;
};
inline V transform(V p,const V rows[4]){
    return contact_geometry::add(rows[3],contact_geometry::add(contact_geometry::add(
        contact_geometry::mul(rows[0],p.x),contact_geometry::mul(rows[1],p.y)),contact_geometry::mul(rows[2],p.z)));
}
inline Status load(Read read,void *context,uintptr_t collider,Snapshot &out){
    out=contact_round_snapshot::Snapshot();Reader r{read,context};Snapshot s;s.collider=collider;
    uintptr_t fields[4]{};uint32_t rowAndType[3]{};
    if(!r.get(collider,fields)||!r.get(fields[0]+0x9c,rowAndType)||!r.get(fields[0]+0x68,s.flags))return r.status;
    std::memcpy(&s.sceneryRow,&rowAndType[0],sizeof s.sceneryRow);s.type=rowAndType[2];
    s.shape=fields[0];s.type>>=28;if(s.type!=1&&s.type!=2)return Status::Invalid;
    V rows[4];
    for(unsigned i=0;i<4;++i){float row[4];if(!r.get(fields[3]+i*16,row))return r.status;
        rows[i]={row[0],row[1],row[2]};
        if(!contact_geometry::finite(rows[i])||!std::isfinite(row[3])||std::fabs(row[3]-(i==3?1.f:0.f))>1e-4f)return Status::Invalid;}
    if(fields[1]){V local[4],world[4];for(unsigned i=0;i<4;++i){if(!r.get(fields[1]+i*12,local[i]))return r.status;
            if(!contact_geometry::finite(local[i]))return Status::Invalid;}
        for(unsigned i=0;i<4;++i){world[i]=transform(local[i],rows);if(i!=3)world[i]=contact_geometry::sub(world[i],rows[3]);}
        // Build vector rows without subtracting a large translation: that loses
        // small axes at distant map coordinates. The native equivalent masks W.
        for(unsigned i=0;i<3;++i)world[i]=contact_geometry::add(contact_geometry::add(
            contact_geometry::mul(rows[0],local[i].x),contact_geometry::mul(rows[1],local[i].y)),contact_geometry::mul(rows[2],local[i].z));
        std::memcpy(rows,world,sizeof rows);
    }
    if(s.type==1){float sphere[4];if(!r.get(s.shape,sphere))return r.status;
        if(!std::isfinite(sphere[3])||sphere[3]<=0)return Status::Invalid;
        s.center=transform({sphere[0],sphere[1],sphere[2]},rows);
        for(unsigned i=0;i<3;++i)s.axes[i]=contact_geometry::mul(rows[i],sphere[3]);
    }else{
        uintptr_t points=0;if(!r.get(s.shape+0x18,points))return r.status;V p[4];
        for(unsigned i=0;i<4;++i)if(!r.get(points+i*12,p[i]))return r.status;
        s.center=transform(p[3],rows);
        for(unsigned i=0;i<3;++i){const V d=contact_geometry::sub(p[i],p[3]);
            s.axes[i]=contact_geometry::add(contact_geometry::add(contact_geometry::mul(rows[0],d.x),contact_geometry::mul(rows[1],d.y)),contact_geometry::mul(rows[2],d.z));}
    }
    if(fields[2]&&!r.get(fields[2]+0x10,s.owner))return r.status;
    if(!contact_geometry::finite(s.center))return Status::Invalid;
    for(auto a:s.axes)if(!contact_geometry::finite(a)||contact_geometry::length(a)<1e-5f)return Status::Invalid;
    const auto status=r.verify();if(status==Status::Ok)out=s;return status;
}
inline bool prepare(const Snapshot &s,V origin,float unitsPerMetre,contact_ellipsoid::Ellipsoid &out){
    out=contact_ellipsoid::Ellipsoid();if(!std::isfinite(unitsPerMetre)||unitsPerMetre<=0||!contact_geometry::finite(origin))return false;
    V axes[3];for(unsigned i=0;i<3;++i)axes[i]=contact_geometry::mul(s.axes[i],1/unitsPerMetre);
    return out.prepare(contact_geometry::mul(contact_geometry::sub(s.center,origin),1/unitsPerMetre),axes);
}
}
