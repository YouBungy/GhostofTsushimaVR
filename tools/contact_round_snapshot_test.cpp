#include "../mod/src/contact_round_snapshot.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_round_snapshot;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
struct Memory {
    unsigned char bytes[4096]{};bool change=false;unsigned reads=0;
    template<class T>void put(uintptr_t a,T value){std::memcpy(bytes+a-0x10000,&value,sizeof value);}
    static bool read(void *p,uintptr_t a,void *out,size_t n){auto &m=*(Memory*)p;
        if(a<0x10000||a-0x10000>sizeof m.bytes||n>sizeof m.bytes-(a-0x10000))return false;
        std::memcpy(out,m.bytes+a-0x10000,n);if(a==0x10000&&m.change&&m.reads++)((unsigned char*)out)[0]^=1;return true;}
};
int main(){
    Memory m;m.put(0x10000,uintptr_t(0x10100));m.put(0x10018,uintptr_t(0x10300));m.put(0x101a4,1u<<28);m.put(0x10168,8u);
    m.put(0x10300,V{0,1,0});m.put(0x10310,V{-1,0,0});m.put(0x10320,V{0,0,1});m.put(0x10330,V{-107883,-337724,5099});m.put(0x1033c,1.f);
    m.put(0x10100,V{2,3,4});m.put(0x1010c,2.f);Snapshot s;
    check(load(Memory::read,&m,0x10000,s)==Status::Ok&&s.center.x==-107886&&s.center.y==-337722&&s.axes[0].y==2&&s.axes[1].x==-2,"sphere center/radius under rotated native world");
    m.put(0x101a4,2u<<28);m.put(0x10118,uintptr_t(0x10400));
    m.put(0x10400,V{12,20,30});m.put(0x1040c,V{10,23,30});m.put(0x10418,V{10,20,34});m.put(0x10424,V{10,20,30});
    check(load(Memory::read,&m,0x10000,s)==Status::Ok&&s.axes[0].y==2&&s.axes[1].x==-3&&s.axes[2].z==4,"four endpoints produce ellipsoid axes");
    m.put(0x10008,uintptr_t(0x10500));m.put(0x10500,V{2,0,0});m.put(0x1050c,V{0,1,0});m.put(0x10518,V{0,0,1});m.put(0x10524,V{1,0,0});
    check(load(Memory::read,&m,0x10000,s)==Status::Ok&&s.axes[0].y==4&&s.center.y==-337703,"local transform composed before world, once");
    contact_ellipsoid::Ellipsoid e;check(prepare(s,{-107883,-337724,5099},100,e)&&std::fabs(e.center.y-.21f)<1e-6,"rebase and units converted once");
    m.change=true;m.reads=0;check(load(Memory::read,&m,0x10000,s)==Status::Changed&&s.shape==0,"mixed native snapshot refused");
    std::puts("native round snapshot: sphere, authored endpoints, local/world composition and consistency PASS");
}
