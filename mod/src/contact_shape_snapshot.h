#pragma once
#include "contact_solid_mesh.h"
#include <cstring>
#include <vector>

// Read-only native solid snapshot. Use only during the verified physics-query
// phase; readable memory alone is not a lifetime/thread-safety guarantee.
// This does not silently turn unsupported native shape types into a miss.
namespace contact_shape_snapshot {
using V=contact_geometry::V;
using Read=bool(*)(void*,uintptr_t,void*,size_t);
enum class Status { Ok,Unavailable,Unsupported,Changed,Invalid };
struct Snapshot {
    uintptr_t collider=0,shape=0,owner=0;
    uint32_t flags=0;int root=-1,sceneryRow=-1;
    V minimum{},maximum{};
    float world[16]{}; // native row-vector affine, still in native units
    std::vector<contact_bsp::Node> nodes;
    std::vector<contact_bsp::Plane> planes;
    std::vector<int8_t> planeMaterials; // Optional native per-plane surface IDs for mixed scenery.
    static bool readPlane(void *p,int index,contact_bsp::Node &n,contact_bsp::Plane &plane){
        const auto &s=*static_cast<Snapshot*>(p);if(index<0||size_t(index)>=s.nodes.size())return false;
        n=s.nodes[index];if(n.plane>=s.planes.size())return false;plane=s.planes[n.plane];return true;
    }
};
template<class T>inline T field(const unsigned char *p,unsigned offset){T v;std::memcpy(&v,p+offset,sizeof v);return v;}
inline bool pointer(uintptr_t p){return p>=0x10000&&p<0x7fffffff0000ull;}
inline Status load(Read read,void *context,uintptr_t collider,Snapshot &out){
    out={};if(!read||!pointer(collider))return Status::Invalid;
    unsigned char c[0x28],header[0xb0],verify[0xb0];float world[16],local[12]{};
    if(!read(context,collider,c,sizeof c))return Status::Unavailable;
    const auto shape=field<uintptr_t>(c,0),worldPtr=field<uintptr_t>(c,0x18),localPtr=field<uintptr_t>(c,8);
    if(!pointer(shape)||!pointer(worldPtr)||(localPtr&&!pointer(localPtr)))return Status::Invalid;
    if(!read(context,shape,header,sizeof header))return Status::Unavailable;
    const auto type=field<uint32_t>(header,0xa4)>>28;if(type!=0)return Status::Unsupported;
    const auto nodePtr=field<uintptr_t>(header,0x38),planePtr=field<uintptr_t>(header,0x40);
    const int root=field<int16_t>(header,0x48),nodeCount=field<int16_t>(header,0x4a);
    const unsigned planeCount=field<uint16_t>(header,0x16);
    if(!pointer(nodePtr)||!pointer(planePtr)||root<0||root>=nodeCount||nodeCount>4096||planeCount==0||planeCount>4096)return Status::Invalid;
    Snapshot s;s.collider=collider;s.shape=shape;s.root=root;s.flags=field<uint32_t>(header,0x68);
    s.sceneryRow=field<int32_t>(header,0x9c);
    s.minimum=field<V>(header,0x50);s.maximum=field<V>(header,0x5c);
    if(!contact_geometry::finite(s.minimum)||!contact_geometry::finite(s.maximum)||
       s.minimum.x>=s.maximum.x||s.minimum.y>=s.maximum.y||s.minimum.z>=s.maximum.z)return Status::Invalid;
    s.nodes.resize(nodeCount);s.planes.resize(planeCount);
    static_assert(sizeof(contact_bsp::Plane)==16);
    if(!read(context,nodePtr,s.nodes.data(),s.nodes.size()*sizeof(s.nodes[0]))||
       !read(context,planePtr,s.planes.data(),s.planes.size()*sizeof(s.planes[0]))||
       !read(context,worldPtr,world,sizeof world)||(localPtr&&!read(context,localPtr,local,sizeof local)))return Status::Unavailable;
    for(float x:world)if(!std::isfinite(x))return Status::Invalid;
    for(float x:local)if(!std::isfinite(x))return Status::Invalid;
    if(std::fabs(world[3])>1e-4f||std::fabs(world[7])>1e-4f||std::fabs(world[11])>1e-4f||std::fabs(world[15]-1)>1e-4f)return Status::Invalid;
    for(auto &p:s.planes){
        const float q=contact_geometry::length(p.normal);
        if(!std::isfinite(q)||q<.98f||q>1.02f||!std::isfinite(p.distance))return Status::Invalid;
        p.normal=contact_geometry::mul(p.normal,1/q);p.distance/=q;
    }
    // Unused reserved nodes (0,1 in captures) may not hold meaningful plane IDs.
    // Walk and validate only nodes reachable from root, with a bounded cycle test.
    unsigned char color[4096]{};struct Work{int i;bool exit;};Work stack[8192];unsigned n=1;stack[0]={root,false};
    while(n){const auto w=stack[--n];if(w.i<0)continue;if(w.i>=nodeCount)return Status::Invalid;
        if(w.exit){color[w.i]=2;continue;}if(color[w.i]==1)return Status::Invalid;if(color[w.i]==2)continue;
        const auto &node=s.nodes[w.i];if(node.plane>=planeCount||n+3>8192)return Status::Invalid;color[w.i]=1;
        stack[n++]={w.i,true};stack[n++]={node.positive,false};stack[n++]={node.negative,false};
    }
    std::memcpy(s.world,world,sizeof world);
    if(localPtr){
        // Collider+8 is four packed XYZ row vectors, NOT a shader 3x4 palette.
        for(unsigned row=0;row<4;++row)for(unsigned axis=0;axis<3;++axis){
            double x=0;for(unsigned k=0;k<3;++k)x+=double(local[row*3+k])*world[k*4+axis];
            if(row==3)x+=world[12+axis];s.world[row*4+axis]=float(x);
        }
    }
    for(float x:s.world)if(!std::isfinite(x))return Status::Invalid;
    const auto binding=field<uintptr_t>(c,0x10);
    if(binding){if(!pointer(binding)||!read(context,binding+0x10,&s.owner,sizeof s.owner))return Status::Unavailable;}
    // Refuse a mixed snapshot if the collider, shape header or transforms moved
    // while copied. The owner ID still needs actor-kind/lifetime validation.
    unsigned char c2[sizeof c];float w2[16],l2[12];
    if(!read(context,collider,c2,sizeof c2)||!read(context,shape,verify,sizeof verify)||!read(context,worldPtr,w2,sizeof w2)||
       (localPtr&&!read(context,localPtr,l2,sizeof l2)))return Status::Unavailable;
    if(std::memcmp(c,c2,sizeof c)||std::memcmp(header,verify,sizeof header)||std::memcmp(world,w2,sizeof world)||
       (localPtr&&std::memcmp(local,l2,sizeof local)))return Status::Changed;
    out=std::move(s);return Status::Ok;
}
}
