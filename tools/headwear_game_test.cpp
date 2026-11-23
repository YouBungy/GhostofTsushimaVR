// Exercise the actual integration include with private native-call stubs. No
// game, runtime, simulator, settings file or installed binary is touched.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <cassert>
#include <cstdarg>
#include "../mod/src/headwear_ids.h"
#include "../mod/src/headwear_runtime.h"
using u8=uint8_t;using u32=uint32_t;using u64=uint64_t;
static u8 *g_base;static wchar_t g_dir[MAX_PATH]{};
static bool g_playFlat=false;
static struct {int xr=4;float unitsPerM=100;}g_cfg;
static std::atomic<u32> g_renderEpoch{1};static u32 tick=10;
static u32 frameCtr(){return tick;}
static bool readable(const void *p,size_t n){
    MEMORY_BASIC_INFORMATION m{};
    return p&&VirtualQuery(p,&m,sizeof m)&&m.State==MEM_COMMIT&&
        !(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))&&n<=uintptr_t(m.BaseAddress)+m.RegionSize-uintptr_t(p);
}
static void logf(const char*,...){}
static constexpr int MH_OK=0;
static int MH_CreateHook(void*,void*,void**){return 1;}
static const char *MH_StatusToString(int){return "fixture";}
namespace fp {
alignas(16)static u8 hero[0x600]{};
struct HidePub{u8 *node;};static bool visible=true;
static bool hideSnapshot(HidePub &p){p.node=hero;return visible;}
static u8 *heroPtr(){return hero;}
static std::atomic<u32> hideFrame{10};static std::atomic<u64> rigEpoch{1};
}
namespace headwear {static std::atomic<int> on{1};}
#include "../mod/src/headwear_runtime.inc"

static unsigned allocations=0,created=0,retired=0,bound=0;
static bool failAllocate=false,expectOverride=false,expectHistory=true;
alignas(16)static u8 temp[16][1024*48]{};
static float uploaded[2][36]{};
static void *allocate(unsigned n,unsigned alignment){assert(n==144&&alignment==16);++allocations;return failAllocate?nullptr:temp[allocations%16];}
static void *initialize(void *p,unsigned type){assert(type==8);memset(p,0,32);return p;}
static void create(void *p,const void *data,unsigned stride,unsigned count,unsigned flags){
    assert(stride==48&&count==3&&flags==12);memcpy(uploaded[created%2],data,144);
    *(uintptr_t*)p=0x10000+(++created);
}
static int descriptor(void *p){return int(*(uintptr_t*)p&0xffff);}
static void retire(void *p){assert(*(uintptr_t*)p);++retired;memset(p,0,32);}
static uintptr_t bind(void*,void*,void *bp,void*,void*,void*,unsigned char,const float*){
    ++bound;const auto b=(u8*)bp;
    const auto cur=*(u8**)(b+8),prev=*(u8**)(b+16);
    assert((headwear::scope.select(*(uintptr_t*)(cur+8),0xaad536)>=0)==expectOverride);
    if(expectHistory)assert((headwear::scope.select(*(uintptr_t*)(prev+8),0xaad57c)>=0)==expectOverride);
    else assert(headwear::scope.previousDescriptor<0);
    return 12345;
}
static void jump(unsigned rva,void *fn){
    u8 code[]={0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0};memcpy(code+2,&fn,8);memcpy(g_base+rva,code,sizeof code);
}
template<class T>static void put(u8 *p,unsigned off,T value){memcpy(p+off,&value,sizeof value);}
static void identity(float *m){memset(m,0,64);m[0]=m[5]=m[10]=m[15]=1;}
int main(){
    g_base=(u8*)VirtualAlloc(nullptr,0x800000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);assert(g_base);
    jump(0x4da5f0,(void*)allocate);jump(0x7e1e80,(void*)initialize);jump(0x7e2750,(void*)create);jump(0x7e1f30,(void*)retire);
    DWORD old;assert(VirtualProtect(g_base,0x800000,PAGE_EXECUTE_READ,&old));FlushInstructionCache(GetCurrentProcess(),g_base,0x800000);
    headwear::originalBind=bind;headwear::originalDescriptor=descriptor;
    alignas(16)u8 instance[0x668]{},templ[0xb0]{},binding[0x80]{},pal[2][0x60]{},part[0x20]{},mesh[0x58]{},renderer[0x30]{};
    renderer[0x21]=0x40;
    float pose[48]{},inverse[36]{},nativeCpu[2][36]{};const uint16_t indices[]={1,2};
    for(unsigned j=0;j<3;++j)inverse[j*12]=inverse[j*12+5]=inverse[j*12+10]=1;
    put(fp::hero,0x2f8,instance);put(instance,0x660,templ);put(templ,0xa8,inverse);
    put(fp::hero,0x508,pose);put(fp::hero,0x510,unsigned(3));
    put(binding,0x68,fp::hero);put(binding,0x20,fp::hero+0x500);put(part,0,mesh);put(mesh,0x50,headwear_ids::keys[0]);
    for(unsigned i=0;i<2;++i){put(pal[i],0,nativeCpu[i]);put(pal[i],8,uintptr_t(0x90000+i*0x100));identity((float*)(pal[i]+0x10));}
    auto prepare=[&]{
        for(unsigned j=0;j<3;++j){identity(pose+j*16);pose[j*16+14]=100.f+j*20.f;}
        fp::hideFrame=tick;
        headwear::before((uintptr_t)fp::hero,pose,3,0,indices,2,false,fp::rigEpoch.load(),tick,g_renderEpoch.load());
        for(unsigned j=1;j<3;++j){memset(pose+j*16,0,48);pose[j*16+14]=100;}
        headwear::after((uintptr_t)fp::hero,pose,fp::rigEpoch.load(),tick);
    };
    auto draw=[&]{
        float before[48];memcpy(before,pose,sizeof pose);u8 original[0x80];memcpy(original,binding,128);
        assert(headwear::bind(nullptr,renderer,binding,nullptr,part,mesh,1,nullptr)==12345);
        assert(!memcmp(before,pose,sizeof pose)&&!memcmp(original,binding,128));
        assert(headwear::scope.current==0&&!headwear::binding);
        assert((headwear_clip::bound.owner!=0)==expectOverride);
        if(expectOverride)assert(headwear_clip::bound.mesh==(uintptr_t)mesh&&headwear_clip::bound.binding==(uintptr_t)binding&&
            headwear_clip::bound.current==*(uintptr_t*)(binding+8)&&headwear_clip::bound.frame==tick);
    };
    prepare();put(binding,8,pal[0]);put(binding,16,pal[1]);draw();assert(created==0);
    ++tick;prepare();put(binding,8,pal[1]);put(binding,16,pal[0]);expectOverride=true;draw();
    assert(created==2&&retired==0&&uploaded[0][23]==120&&uploaded[1][23]==120);
    draw();assert(created==2); // Multiple eyes/passes do not repeatedly allocate.
    renderer[0x21]=0;expectHistory=false;draw();assert(created==2);
    renderer[0x21]=0x40;expectHistory=true;draw();assert(created==2); // complete pair serves both native uses
    put(mesh,0x50,uint64_t(0x77d44908111fc626ULL));expectOverride=false;draw();assert(created==2);
    put(mesh,0x50,headwear_ids::keys[0]);fp::visible=false;draw();fp::visible=true;
    headwear::on=0;draw();headwear::on=1;
    ++tick;prepare();put(binding,8,pal[0]);put(binding,16,pal[1]);failAllocate=true;draw();
    assert(retired==2&&created==2);failAllocate=false;expectOverride=true;draw();assert(created==4);
    ++g_renderEpoch;++tick;prepare();expectOverride=false;draw();assert(created==4);
    ++fp::rigEpoch;++tick;prepare();draw();assert(created==4);
    // Native AAD450 does not fetch history without renderer+21 bit40. A
    // current-only pass must not depend on the absent previous pose palette.
    for(auto &p:headwear::palettes)p={};
    renderer[0x21]=0;expectHistory=false;expectOverride=true;
    put(binding,16,(u8*)nullptr); // cold start: no previous identity and no populated cache slots
    const unsigned beforeCurrentOnly=created;draw();assert(created==beforeCurrentOnly+1);
    draw();assert(created==beforeCurrentOnly+1); // same current-only pass reuses resource
    put(binding,16,pal[1]);
    renderer[0x21]=0x40;expectHistory=true;expectOverride=false;draw();
    assert(created==beforeCurrentOnly+1); // motion pass still needs actual history
    renderer[0x21]=0;expectHistory=false;expectOverride=true;
    put(binding,16,(u8*)nullptr);draw(); // previous pointer is unused by this native path
    put(binding,16,pal[1]);renderer[0x21]=0x40;expectHistory=true;expectOverride=false;draw();
    put(pal[1],0,(float*)nullptr);expectHistory=false;expectOverride=true;draw(); // native empty-history fallback
    put(pal[1],0,nativeCpu[1]);expectHistory=true;expectOverride=false;draw();
    for(auto &p:headwear::gpu)headwear::retire(p);
    assert(retired==created);VirtualFree(g_base,0,MEM_RELEASE);
    std::puts("headwear integration: hat-only binder, unchanged pose/binding, current-only and required paired history, allocation failure, loads PASS");
}
