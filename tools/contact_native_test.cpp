#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cassert>
#include <vector>
using u8=unsigned char;using u64=uint64_t;
static u8 *g_base=nullptr;static bool g_playFlat=false;
static wchar_t g_dir[MAX_PATH]{};static struct {int xr=4;}g_cfg;
static void logf(const char*,...){}
static bool readable(const void *p,size_t bytes){
    MEMORY_BASIC_INFORMATION m{};
    return p&&VirtualQuery(p,&m,sizeof m)&&m.State==MEM_COMMIT&&!(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))&&
        uintptr_t(p)>=uintptr_t(m.BaseAddress)&&bytes<=m.RegionSize&&uintptr_t(p)-uintptr_t(m.BaseAddress)<=m.RegionSize-bytes;
}
enum MH_STATUS{MH_OK};
static MH_STATUS MH_CreateHook(void*,void*,void**){return MH_OK;}
static const char *MH_StatusToString(MH_STATUS){return "fixture";}
namespace fp {static u8 hero[0x40];static u8 *heroPtr(){return hero;}}
#include "../mod/src/contact_native.h"
alignas(16) static u8 collider[0x28],shape[0xb0];
static float transform[16];
static unsigned engineCalls=0,privateCalls=0,observations=0;static uintptr_t observedCaller=0;
static bool failQuery=false;
static int engine(u8 *manager,unsigned flags,unsigned count,const float *rays,const void *filter,u8 **heads,unsigned capacity,u8 *storage){
    assert(manager==(u8*)0x12340000&&flags==0);
    if(count==4){++engineCalls;assert(rays&&filter&&heads&&storage&&capacity==256);return 2;}
    ++privateCalls;assert(count==1&&capacity==segment_query::Scratch::capacity);
    const auto f=(const segment_query::Filter*)filter;
    assert(!f->accepts(f->context,collider)); // enum only, no native narrowphase
    return failQuery?-1:0;
}
static int observer(u8 *manager,unsigned flags,unsigned count,const float *rays,const void *filter,u8 **heads,unsigned capacity,u8 *storage){
    ++observations;observedCaller=contact_native::caller();
    return contact_native::original(manager,flags,count,rays,filter,heads,capacity,storage);
}
template<class T>static void put(u8 *p,T value){memcpy(p,&value,sizeof value);}
int main(){
    std::vector<u8> image(0x3400000);g_base=image.data();
    auto dos=(IMAGE_DOS_HEADER*)g_base;dos->e_lfanew=0x100;
    auto nt=(IMAGE_NT_HEADERS64*)(g_base+0x100);nt->OptionalHeader.SizeOfImage=(DWORD)image.size();
    put(collider,uintptr_t(shape));put(collider+0x18,uintptr_t(transform));
    put(shape+0xa4,1u<<28);put(shape+0x68,8u);put(shape+0xc,20.f);
    for(unsigned i=0;i<4;++i)transform[i*5]=1;
    transform[12]=10000;transform[13]=20000;transform[14]=30000;
    contact_native::original=engine;contact_native::observer=observer;
    float rays[32]{};u8 *heads[4]{};u8 storage[128]{};
    uintptr_t nativeFilter[2]{uintptr_t(g_base)+0x66e430,0};
    assert(contact_native::hook((u8*)0x12340000,0,4,rays,nativeFilter,heads,256,storage)==2);
    assert(engineCalls==1&&observations==1&&observedCaller&&contact_native::caller()==0&&!privateCalls);
    const auto request=[](){const auto now=contact_native::nowNs();return contact_service::Request{1,now,0,uintptr_t(fp::hero),uintptr_t(fp::hero),100,
        {10000,20000,30000},{9900,19900,29900},{10100,20100,30100}};};
    auto r=request();assert(contact_native::service.submit(r));contact_native::enabled=true;
    contact_native::callerAddress=uintptr_t(g_base)+0x5944c1;
    contact_native::acquire((u8*)0x12340000,0,4,nativeFilter,256,2);
    assert(!privateCalls&&!contact_native::service.read(1,contact_native::nowNs()));
    contact_native::callerAddress=uintptr_t(g_base)+0x66b0ae;
    contact_native::acquire((u8*)0x12340000,0,4,nativeFilter,256,2);
    assert(privateCalls==1&&contact_native::captures==1);
    contact_native::poll();auto scene=contact_native::service.read(1,contact_native::nowNs());assert(scene);
    contact_scene::QueryContext context{scene.get(),scene->epoch,scene->time,true,true};
    contact_constraints::Sweep sweep{{99.5f,200,300},{100.5f,200,300},.05f,contact_constraints::Part::Hand};contact_constraints::Hit hit;
    assert(contact_scene::query(&context,&sweep,1,&hit)&&hit.touching&&fabsf(hit.fraction-.25f)<.0001f);
    assert(!hit.motionKnown); // one source copy is not motion history
    r=request();assert(contact_native::service.submit(r));failQuery=true;
    contact_native::acquire((u8*)0x12340000,0,4,nativeFilter,256,2);contact_native::poll();
    assert(!contact_native::service.read(1,contact_native::nowNs()));
    assert(scene->surfaces.size()==1); // previous consumer owns its immutable data
    contact_native::enabled=false;contact_native::callerAddress=0;
    puts("actual native contact adapter: untouched original return, diagnostic caller forwarding, verified phase gate, owned scene hand sweep, failed-query invalidation PASS");
}
