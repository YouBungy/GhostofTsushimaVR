#include "../mod/src/contact_terrain_snapshot.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace contact_terrain_snapshot;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
struct Memory {
    std::vector<unsigned char> data=std::vector<unsigned char>(2*1024*1024);
    unsigned heightReads=0;bool fail=false,change=false;
    template<class T>void put(uintptr_t address,T v){std::memcpy(data.data()+address-0x10000,&v,sizeof v);}
    static bool read(void *p,uintptr_t a,void *out,size_t bytes){auto &m=*(Memory*)p;
        if(m.fail||a<0x10000||a-0x10000>m.data.size()||bytes>m.data.size()-(a-0x10000))return false;
        std::memcpy(out,m.data.data()+a-0x10000,bytes);
        if(a>=0x20000&&a<0x130000&&++m.heightReads>3&&m.change)((unsigned char*)out)[0]^=1;
        return true;
    }
};
static uint32_t id(int x,int y,unsigned half){return uint32_t(uint16_t(y))<<16|uint32_t(x+0x4000)<<1|half;}
int main(){
    Memory m;constexpr uintptr_t manager=0x10000,tiles=0x11000,buckets=0x12000,entry=0x12100,resources=0x13000;
    Layout layout{0x14000,0x15000,0x16000};
    m.put(manager+0x300,tiles);m.put(manager+0x458,3);m.put(manager+0x424,1u);m.put(manager+0x430,buckets);m.put(manager+0x3f0,resources);
    m.put(tiles,0);m.put(tiles+4,0);m.put(buckets,entry);
    struct Entry{int lod,x,y,index;uint32_t hash,pad;uintptr_t next;};m.put(entry,Entry{0,0,0,0,0,0,0});m.put(resources,0);
    m.put(layout.resources+8,uintptr_t(0x17000));m.put(0x17030,uintptr_t(0x20000));
    for(unsigned y=0;y<513;++y)for(unsigned x=0;x<513;++x)m.put(0x20000+(y*513+x)*4,float(x+10*y));
    Triangle t;
    check(load(Memory::read,&m,manager,layout,id(4,7,0),0,t)==Status::Ok,"loaded tile");
    check(t.vertex[0].z==74&&t.vertex[1].z==75&&t.vertex[2].z==85&&t.vertex[2].y==8*39.0625f,"first triangle uses three correct heights");
    check(load(Memory::read,&m,manager,layout,id(4,7,1),0,t)==Status::Ok&&t.vertex[1].z==85&&t.vertex[2].z==84,"other triangle winding and diagonal");
    m.put(layout.attributeStride,513u);m.put(layout.resources+0x28,uintptr_t(0x17100));m.put(0x17130,uintptr_t(0x140000));
    m.put(layout.heightOffsets,3.f);m.put(layout.heightOffsets+16,-2.f);
    m.put<uint8_t>(0x140000+7*513+4,0);m.put<uint8_t>(0x140000+8*513+5,1);m.put<uint8_t>(0x140000+8*513+4,2);
    check(load(Memory::read,&m,manager,layout,id(4,7,1),512,t)==Status::Ok&&t.vertex[0].z==72&&t.vertex[1].z==88&&t.vertex[2].z==84,"native flagged height offsets");
    m.put(entry,Entry{1,0,0,0,997,0,0});
    check(load(Memory::read,&m,manager,layout,id(5,8,1),0,t)==Status::Ok&&t.lod==1&&t.gridX==4&&t.gridY==8&&t.half==0&&t.vertex[0].z==42,"coarse tile snaps and chooses matching half");
    check(load(Memory::read,&m,manager,layout,id(4,9,0),0,t)==Status::Ok&&t.half==1,"coarse triangle other half");
    check(load(Memory::read,&m,manager,layout,id(5,9,1),0,t)==Status::Ok&&t.half==1,"equal remainder preserves requested diagonal half");
    m.put(entry,Entry{0,-1,-1,1,uint32_t(-104),0,0});m.put(tiles+0x38,-512);m.put(tiles+0x3c,-512);m.put(resources+4,0);
    check(load(Memory::read,&m,manager,layout,id(-1,-1,0),0,t)==Status::Ok&&t.localX==511&&t.localY==511&&t.vertex[2].x==0&&t.vertex[2].y==0,"negative coordinates and tile edge");
    check(load(Memory::read,&m,manager,layout,id(-513,-1,0),0,t)==Status::Unavailable,"missing tile is unavailable");
    m.put(entry,Entry{0,0,0,0,0,0,entry});
    check(load(Memory::read,&m,manager,layout,id(513,0,0),0,t)==Status::Invalid,"cyclic hash chain refused");
    m.put(entry,Entry{0,0,0,0,0,0,0});m.put(resources,-1);
    check(load(Memory::read,&m,manager,layout,id(4,7,0),0,t)==Status::Unavailable,"unloaded resource refused");m.put(resources,0);
    m.heightReads=0;m.change=true;
    check(load(Memory::read,&m,manager,layout,id(4,7,0),0,t)==Status::Changed&&t.tile==-1,"mixed terrain snapshot refused");m.change=false;
    m.fail=true;check(load(Memory::read,&m,manager,layout,id(4,7,0),0,t)==Status::Unavailable,"failed read");
    std::puts("native terrain snapshot: both triangles, LOD, negative cells, attributes, unavailable and changed data PASS");
}
