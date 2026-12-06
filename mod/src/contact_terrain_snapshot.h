#pragma once
#include "contact_geometry.h"
#include <cstdint>
#include <cstring>
#include <vector>

// Read-only counterpart of native terrain triangle construction (62ADC0), not
// a call through an unverified ABI. Positions are in native game units. The
// caller must acquire this in a physics phase with terrain lifetime guaranteed.
// A missing/unloaded tile is unavailable, never a successful collision miss.
namespace contact_terrain_snapshot {
using V=contact_geometry::V;
using Read=bool(*)(void*,uintptr_t,void*,size_t);
enum class Status { Ok,Unavailable,Invalid,Changed };
struct Triangle {
    V vertex[3]{};
    int gridX=0,gridY=0,lod=0,tile=-1,localX=0,localY=0;
    unsigned half=0;
    uintptr_t heights=0;
};
inline int floorDivide(int x,int d){return x>=0?x/d:int((int64_t(x)-d+1)/d);}
inline bool pointer(uintptr_t p){return p>=0x10000&&p<0x7fffffff0000ull;}
struct Reader {
    Read read=nullptr;void *context=nullptr;
    struct Part { uintptr_t address; unsigned size; unsigned char data[32]; };
    // One native callback owns the entire patch. Adjacent triangles share the
    // tile lookup, resources and vertices. A slot collision only costs a reread.
    std::vector<Part> parts;
    unsigned recent[512]{};
    unsigned triangleReads=0;
    Status status=Status::Ok;
    template<class T>bool get(uintptr_t p,T &out){
        static_assert(sizeof(T)<=32);
        if(status!=Status::Ok)return false;
        if(!pointer(p)||++triangleReads>96){status=Status::Invalid;return false;}
        auto &slot=recent[(p*0x9e3779b97f4a7c15ull)>>55];
        if(slot){
            const auto &old=parts[slot-1];
            if(old.address==p && old.size==sizeof(T)){
                std::memcpy(&out,old.data,sizeof(T));return true;
            }
        }
        Part part{p,sizeof(T),{}};
        if(!read||!read(context,p,part.data,sizeof(T))){status=Status::Unavailable;return false;}
        parts.push_back(part);
        slot=static_cast<unsigned>(parts.size());
        std::memcpy(&out,part.data,sizeof(T));return true;
    }
    Status verify(){
        if(status!=Status::Ok)return status;
        unsigned char bytes[32];
        for(const auto &v:parts){
            if(!read(context,v.address,bytes,v.size))return Status::Unavailable;
            if(std::memcmp(bytes,v.data,v.size))return Status::Changed;
        }
        return Status::Ok;
    }
};
// Module-relative globals are supplied explicitly, keeping synthetic tests and
// consumers independent of process globals and private capture files.
struct Layout {
    uintptr_t resources=0;       // module+339C040, 64 bytes per loaded resource
    uintptr_t attributeStride=0;// module+339C038
    uintptr_t heightOffsets=0;   // module+112A468; second offset is +16
};
// Only consume decoded geometry after Reader::verify validates the entire patch.
inline Status decode(Reader &r,uintptr_t manager,const Layout &layout,uint32_t id,uint32_t flags,Triangle &out){
    if(!r.read||!pointer(manager))return Status::Invalid;
    r.triangleReads=0;
    Triangle t;
    const int x=int((id>>1)&0x7fff)-0x4000,y=int(int32_t(id)>>16);
    uintptr_t tiles=0,buckets=0,resources=0;int base[2]{},levels=0;unsigned bucketCount=0;
    if(!r.get(manager+0x300,tiles)||!r.get(tiles,base)||!r.get(manager+0x458,levels)||
       !r.get(manager+0x424,bucketCount)||!r.get(manager+0x430,buckets)||
       !r.get(manager+0x3f0,resources))return r.status;
    if(levels<=0||levels>16||bucketCount>1048576||
       std::abs(int64_t(base[0]))>1048576||std::abs(int64_t(base[1]))>1048576)return Status::Invalid;
    int tx=floorDivide(x-base[0],512),ty=floorDivide(y-base[1],512);
    struct Entry{int lod,x,y,index;uint32_t hash,padding;uintptr_t next;};
    static_assert(sizeof(Entry)==32);
    for(int lod=0;lod<levels&&t.tile<0;++lod,tx=floorDivide(tx,2),ty=floorDivide(ty,2)){
        if(!bucketCount)break;
        const uint32_t hash=uint32_t(lod)*997u+uint32_t(tx)+uint32_t(ty)*103u;
        uintptr_t entry=0;if(!r.get(buckets+(hash%bucketCount)*8ull,entry))return r.status;
        unsigned links=0;
        while(entry){
            if(++links>32)return Status::Invalid;
            Entry e{};if(!r.get(entry,e))return r.status;
            if(e.hash==hash&&e.lod==lod&&e.x==tx&&e.y==ty){t.tile=e.index;t.lod=lod;break;}
            if(e.next==entry)return Status::Invalid;entry=e.next;
        }
    }
    if(t.tile<0)return Status::Unavailable;
    if(t.tile>65535)return Status::Invalid;
    int origin[2]{},resource=-1;
    if(!r.get(tiles+uintptr_t(t.tile)*0x38,origin)||!r.get(resources+uintptr_t(t.tile)*4,resource))return r.status;
    if(resource<0)return Status::Unavailable;
    if(resource>65535)return Status::Invalid;
    uintptr_t buffer=0;
    const auto resourceAt=layout.resources+uintptr_t(resource)*64;
    if(!r.get(resourceAt+8,buffer)||!r.get(buffer+0x30,t.heights))return r.status;
    if(!pointer(t.heights))return Status::Unavailable;
    t.gridX=x;t.gridY=y;t.half=id&1;
    const int stride=1<<t.lod;
    if(t.lod==0){t.localX=x&511;t.localY=y&511;}
    else{
        if(std::abs(int64_t(origin[0]))>1048576||std::abs(int64_t(origin[1]))>1048576)return Status::Invalid;
        t.localX=floorDivide(x-origin[0],stride);t.localY=floorDivide(y-origin[1],stride);
        t.gridX=origin[0]+t.localX*stride;t.gridY=origin[1]+t.localY*stride;
        if(x-t.gridX>y-t.gridY)t.half=0;
        else if(x-t.gridX<y-t.gridY)t.half=1;
    }
    if(t.localX<0||t.localY<0||t.localX>=512||t.localY>=512)return Status::Invalid;
    constexpr float cell=39.0625f;
    const float step=cell*stride;
    const unsigned column[3]={0,1,t.half?0u:1u},row[3]={0,t.half?1u:0u,1};
    unsigned attrStride=0;uintptr_t attributes=0;float offsets[2]{};
    if(flags&512u){
        if(!r.get(layout.attributeStride,attrStride)||!r.get(resourceAt+0x28,buffer)||
           !r.get(buffer+0x30,attributes)||!r.get(layout.heightOffsets,offsets[1])||
           !r.get(layout.heightOffsets+16,offsets[0]))return r.status;
        if(attrStride<513||attrStride>65536||!pointer(attributes)||
           !std::isfinite(offsets[0])||!std::isfinite(offsets[1]))return Status::Invalid;
    }
    for(unsigned i=0;i<3;++i){
        const unsigned xx=unsigned(t.localX)+column[i],yy=unsigned(t.localY)+row[i];
        float h=0;if(!r.get(t.heights+(yy*513ull+xx)*4,h))return r.status;
        if(flags&512u){uint8_t a=0;if(!r.get(attributes+yy*uint64_t(attrStride)+xx,a))return r.status;
            if((a&3)<2)h+=offsets[a&3];}
        t.vertex[i]={t.gridX*cell+column[i]*step,t.gridY*cell+row[i]*step,h};
        if(!contact_geometry::finite(t.vertex[i]))return Status::Invalid;
    }
    out=t;return Status::Ok;
}
inline Status load(Read read,void *context,uintptr_t manager,const Layout &layout,
                   uint32_t id,uint32_t flags,Triangle &out){
    out=Triangle{};
    Reader r{read,context};
    Triangle t;
    auto status=decode(r,manager,layout,id,flags,t);
    if(status==Status::Ok)status=r.verify();
    if(status==Status::Ok)out=t;
    return status;
}
}
