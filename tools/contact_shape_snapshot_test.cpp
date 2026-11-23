#include "../mod/src/contact_shape_snapshot.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_shape_snapshot;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
struct Memory {
    unsigned char data[4096]{};unsigned calls=0;bool fail=false,change=false;
    template<class T>void put(unsigned offset,T value){std::memcpy(data+offset,&value,sizeof value);}
    static bool read(void *p,uintptr_t address,void *out,size_t bytes){auto &m=*(Memory*)p;++m.calls;
        if(m.fail||address<0x10000||address-0x10000>sizeof m.data||bytes>sizeof m.data-(address-0x10000))return false;
        std::memcpy(out,m.data+address-0x10000,bytes);
        if(m.change&&address==0x10100&&m.calls>3)((unsigned char*)out)[0]^=1;
        return true;
    }
};
int main(){
    Memory m;m.put<uintptr_t>(0,0x10100);m.put<uintptr_t>(0x18,0x10200);
    m.put<uintptr_t>(0x138,0x10300);m.put<uintptr_t>(0x140,0x10400);
    m.put<int16_t>(0x148,0);m.put<int16_t>(0x14a,1);m.put<uint16_t>(0x116,1);
    m.put<V>(0x150,{-1,-1,-1});m.put<V>(0x15c,{1,1,1});
    for(unsigned i=0;i<4;++i)m.put<float>(0x200+(i*5)*4,1);
    m.put<contact_bsp::Node>(0x300,{0,-1,-1});m.put<contact_bsp::Plane>(0x400,{{1,0,0},0});
    Snapshot s;check(load(Memory::read,&m,0x10000,s)==Status::Ok&&s.nodes.size()==1,"bounded solid snapshot");
    m.put<uintptr_t>(8,0x10500);m.put<float>(0x500,1);m.put<float>(0x510,1);m.put<float>(0x520,1);m.put<float>(0x524,3);
    m.put<float>(0x230,10);
    check(load(Memory::read,&m,0x10000,s)==Status::Ok&&s.world[12]==13,"packed local transform composes with world once");
    m.fail=true;check(load(Memory::read,&m,0x10000,s)==Status::Unavailable&&s.nodes.empty(),"failed reads clear output");m.fail=false;
    m.change=true;m.calls=0;check(load(Memory::read,&m,0x10000,s)==Status::Changed&&s.nodes.empty(),"mixed snapshot refused");m.change=false;
    m.put<uint32_t>(0x1a4,3u<<28);check(load(Memory::read,&m,0x10000,s)==Status::Unsupported,"terrain is not silently treated as miss");m.put<uint32_t>(0x1a4,0);
    m.put<contact_bsp::Node>(0x300,{0,0,-1});check(load(Memory::read,&m,0x10000,s)==Status::Invalid,"cyclic native tree refused");
    std::puts("native contact snapshot: bounded read-only copy, transforms, changes, unsupported types and cycles PASS");
}
