#include "../mod/src/contact_capture.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_capture;
static void check(bool b,const char *message){if(!b){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
struct Memory {
    std::vector<unsigned char> data=std::vector<unsigned char>(2*1024*1024);
    std::vector<uintptr_t> candidates;bool inside=false,failClass=false,changeOwner=false,changeClass=false,loseClass=false,enemyGear=false;unsigned reads=0,ownerReads=0,classReads=0;
    template<class T>void put(uintptr_t p,T v){std::memcpy(data.data()+p-0x10000,&v,sizeof v);}
    static bool read(void *p,uintptr_t a,void *out,size_t n){auto &m=*(Memory*)p;
        check(m.inside,"engine data read outside candidate callback");++m.reads;
        if(a<0x10000||a-0x10000>m.data.size()||n>m.data.size()-(a-0x10000))return false;
        std::memcpy(out,m.data.data()+a-0x10000,n);
        if(m.changeOwner&&a==0x10510&&++m.ownerReads>1)*static_cast<uintptr_t*>(out)+=16;
        return true;
    }
    static bool classify(void *p,uintptr_t,Kind &kind){auto &m=*(Memory*)p;check(m.inside,"classification outside callback");++m.classReads;kind=m.enemyGear?Kind::ActorAttachment:m.changeClass&&m.classReads>1?Kind::Living:Kind::World;return !m.failClass&&!(m.loseClass&&m.classReads>1);}
    static int query(void *p,unsigned flags,unsigned count,const segment_query::Ray*,const segment_query::Filter *filter,segment_query::NativeHit**,unsigned,segment_query::NativeHit*){
        auto &m=*(Memory*)p;check(flags==0&&count==1,"native adapter bounds query contract");
        for(auto id:m.candidates){m.inside=true;const bool accepted=filter->accepts(filter->context,(void*)id);m.inside=false;check(!accepted,"enumeration must never invoke native narrowphase");}return 0;
    }
};
static void sphere(Memory &m){
    m.candidates={0x10000,0x10000};m.put(0x10000,uintptr_t(0x10100));m.put(0x10018,uintptr_t(0x10300));
    m.put(0x10010,uintptr_t(0x10500));m.put(0x10510,uintptr_t(0x10600));
    m.put(0x101a4,1u<<28);m.put(0x10168,8u);m.put(0x10100,V{0,0,0});m.put(0x1010c,20.f);
    for(unsigned i=0;i<4;++i)m.put(0x10300+i*20,1.f);
    m.put(0x10330,V{10000,20000,30000});
}
static Batch batch(Memory &m){Batch b;b.source={Memory::read,&m,Memory::classify,&m,0,{},8};
    b.originNative={10000,20000,30000};b.minimumNative={9900,19900,29900};b.maximumNative={10100,20100,30100};return b;}
int main(){
    Memory m;sphere(m);Batch b=batch(m);segment_query::Scratch scratch;
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.complete&&b.shapes.size()==1&&b.seenCount==1,"duplicate candidate copied once");
    const unsigned reads=m.reads;std::fill(m.data.begin(),m.data.end(),0); // engine memory gone
    auto scene=b.prepare(1,1000000000);check(scene&&m.reads==reads,"preparation survives engine memory retirement");
    QueryContext q{scene.get(),1,1000000000,true,false};Sweep sweep{{99.5f,200,300},{100.5f,200,300},.05f,Part::Hand};Hit hit;
    check(contact_scene::query(&q,&sweep,1,&hit)&&hit.touching&&std::fabs(hit.fraction-.25f)<1e-4,"owned prepared sphere gives correct world contact");
    sphere(m);m.changeOwner=true;m.ownerReads=0;b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Changed&&!b.prepare(1,1),"owner changes cannot create complete scene");m.changeOwner=false;
    m.changeClass=true;m.classReads=0;b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Changed&&!b.complete,"unchanged attachment pointer with changed actor class is refused");m.changeClass=false;
    m.loseClass=true;m.classReads=0;b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Changed&&!b.complete,"retired actor after geometry copy is refused");m.loseClass=false;
    m.failClass=true;b=batch(m);check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Invalid,"unclassified candidate is not treated as clear space");m.failClass=false;
    m.put(0x101a4,7u<<28);b=batch(m);check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Unsupported&&!b.complete,"unsupported solid invalidates whole coverage");
    m.enemyGear=true;b=batch(m);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.complete&&b.ignored==1&&b.shapes.empty(),"enemy weapon excluded before unsupported geometry can block the scene");m.enemyGear=false;
    m.put(0x10168,4u);b=batch(m);check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.ignored==1&&b.shapes.empty(),"native filter excludes non-solid without guessing geometry");
    sphere(m);m.candidates.push_back(0x10800);m.put(0x10800,uintptr_t(0x10900));m.put(0x10818,uintptr_t(0x10300));
    m.put(0x10968,8u);m.put(0x10938,uintptr_t(0x10b00));m.put(0x10940,uintptr_t(0x10c00));
    m.put<int16_t>(0x10948,0);m.put<int16_t>(0x1094a,6);m.put<uint16_t>(0x10916,6);
    m.put(0x10950,V{-10,-10,-10});m.put(0x1095c,V{10,10,10});
    const V normals[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    for(unsigned i=0;i<6;++i){m.put(0x10b00+i*6,contact_bsp::Node{uint16_t(i),int16_t(i==5?-1:i+1),-1});m.put(0x10c00+i*16,contact_bsp::Plane{normals[i],10});}
    b=batch(m);check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.shapes.size()==2,"mixed round/BSP batch acquired");
    check(bool(b.prepare(1,1000000000)),"mixed owned BSP and round scene prepared");
    b.bytes=Batch::maxBytes;unsigned char unused=0;const unsigned before=m.reads;
    check(!b.read(0x10000,&unused,1)&&b.status==contact_capture::Status::Capacity&&m.reads==before,"byte budget rejects before engine read");
    // Loaded terrain, with a large translated world. Its heights retire before BVH construction.
    m=Memory{};m.candidates={0x18000};m.put(0x18000,uintptr_t(0x18100));m.put(0x18018,uintptr_t(0x18300));m.put(0x181a4,3u<<28);m.put(0x18168,8u);
    for(unsigned i=0;i<4;++i)m.put(0x18300+i*20,1.f);m.put(0x18330,V{10000,20000,30000});
    constexpr uintptr_t manager=0x10000,tiles=0x11000,buckets=0x12000,entry=0x12100,resources=0x13000;
    const contact_terrain_snapshot::Layout layout{0x14000,0x15000,0x16000};
    m.put(manager+0x300,tiles);m.put(manager+0x458,1);m.put(manager+0x424,1u);m.put(manager+0x430,buckets);m.put(manager+0x3f0,resources);
    m.put(buckets,entry);m.put(resources,0); // zero-filled entry = loaded LOD0 tile 0,0
    m.put(layout.resources+8,uintptr_t(0x17000));m.put(0x17030,uintptr_t(0x20000));
    b=batch(m);b.minimumNative={10001,20001,29950};b.maximumNative={10070,20070,30050};b.source.terrain=manager;b.source.layout=layout;
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok&&b.shapes[0].terrain.size()==8,"terrain coverage inverse-transform and both triangle halves");
    m.put(resources,-1);check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Unavailable&&!b.prepare(1,1),"unloaded terrain is not empty space");m.put(resources,0);
    check(b.acquire(Memory::query,&m,scratch)==contact_capture::Status::Ok,"valid terrain recovers after missing resource");
    std::fill(m.data.begin(),m.data.end(),0);scene=b.prepare(1,1000000000);check(bool(scene),"owned terrain preparation after resource unload");
    q.scene=scene.get();sweep={{100.3f,200.3f,300.4f},{100.3f,200.3f,299.6f},.03f,Part::Hand};
    check(contact_scene::query(&q,&sweep,1,&hit)&&hit.touching&&std::fabs(hit.fraction-.4625f)<.0001,"terrain swept hand contact retains world position");
    std::puts("contact acquisition: callback lifetime, retirement, ownership changes, complete coverage, native filtering and terrain PASS");
}
