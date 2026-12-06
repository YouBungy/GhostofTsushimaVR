// Actual dedicated native-draw integration; no game, GPU, simulator or settings.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include "../mod/src/game_layout.h"
#include "../mod/src/headwear_ids.h"
using u8=uint8_t;using u32=uint32_t;using u64=uint64_t;
static u8 *g_base;static bool g_playFlat=false;
static struct {int xr=4;}g_cfg;
static std::atomic<int>g_zPhase{-1};static std::atomic<u32>g_renderEpoch{2};static u32 tick=40;
static u32 frameCtr(){return tick;}
static bool readable(const void *p,size_t n){MEMORY_BASIC_INFORMATION m{};return p&&VirtualQuery(p,&m,sizeof m)&&m.State==MEM_COMMIT&&!(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))&&n<=uintptr_t(m.BaseAddress)+m.RegionSize-uintptr_t(p);}
static void logf(const char*,...){}
static constexpr int MH_OK=0;static int MH_CreateHook(void*,void*,void**){return 1;}
static const char *MH_StatusToString(int){return "fixture";}
namespace fp {
alignas(16)static u8 hero[0x600]{};struct HidePub{u8 *node;};
static bool hidden=true;static u8 *heroPtr(){return hero;}
static bool hideSnapshot(HidePub&p){p.node=hero;return hidden;}
static std::atomic<u32>hideFrame{40};static std::atomic<u64>rigEpoch{3};
}
namespace headwear{static std::atomic<int>on{1};}
#include "../mod/src/headwear_clip.inc"
template<class T>static void put(u8 *p,size_t off,T v){memcpy(p+off,&v,sizeof v);}
static unsigned expectedBit=0,nativeCalls=0;static bool nested=false,changeNativeBit=false;
alignas(16)static u8 ctx[0x2a70]{},otherCtx[0x2a70]{},renderer[0x30]{},record[0x28]{},binding[0x70]{},part[0x20]{},mesh[0x58]{},palette[0x50]{};
static void nativeDraw(void*r,void*c,void*rec){
    ++nativeCalls;auto*p=(u8*)c;assert((headwear_clip::KeyScope::bits(p)&0x10)==expectedBit);
    // Mimic 5018C0's normal cache selection and dirty clear, including a PSO
    // hash change. The wrapper must leave these cache-owned bytes untouched.
    assert(p[0x171]||expectedBit==0x10);p[0x171]=0;
    put(p,0x128,uint64_t(0x12345678));put(p,0x130,uint32_t(0x34567890));
    put(p,0x10,headwear_clip::KeyScope::bits(p)|0x80u);
    if(changeNativeBit)headwear_clip::KeyScope::write(p,expectedBit^0x10);
    if(nested){
        nested=false;const auto saved=headwear_clip::bound;headwear_clip::bound={};
        expectedBit=0x10;headwear_clip::draw(r,c,rec);assert((headwear_clip::KeyScope::bits(p)&0x10)==0);
        headwear_clip::draw(r,otherCtx,rec);assert((headwear_clip::KeyScope::bits(otherCtx)&0x10)==0x10);
        headwear_clip::bound=saved;expectedBit=0;
    }
}
int main(){
    g_base=(u8*)VirtualAlloc(nullptr,GV_RVA(0x33761e0)+sizeof(void*),MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);assert(g_base);
    alignas(16)u8 frame[0x20]{},target[0x630]{},attachment[0x20]{},depth[0x80]{},shadow[0x80]{};
    put(g_base,GV_RVA(0x33761e0),frame);put(frame,0x18,target);put(target,0x620,int(1));put(target,0x88+0xa8+0x10,depth);
    put(ctx,0x2a60,g_base+GV_RVA(0x1edc030));put(ctx,0x308,attachment);put(attachment,0x18,depth);
    put(record,0x10,binding);put(record,0x18,part);put(part,0,mesh);put(mesh,0x50,headwear_ids::keys[0]);
    put(binding,0x68,fp::hero);put(binding,0x20,fp::hero+0x500);put(binding,8,palette);put(palette,0,uintptr_t(0x100000));
    headwear_clip::installed=true;headwear_clip::originalDraw=nativeDraw;
    auto arm=[&]{headwear_clip::bound={(uintptr_t)ctx,(uintptr_t)renderer,(uintptr_t)binding,(uintptr_t)part,(uintptr_t)mesh,(uintptr_t)fp::hero,(uintptr_t)palette,uintptr_t(0x100000),fp::rigEpoch.load(),tick,g_renderEpoch.load()};};
    auto reset=[&]{put(ctx,0x10,0x12u);ctx[0x171]=0;put(otherCtx,0x10,0x12u);otherCtx[0x171]=0;};
    auto run=[&](bool accept){reset();expectedBit=accept?0:0x10;headwear_clip::draw(renderer,ctx,record);
        assert(headwear_clip::top==nullptr&&headwear_clip::KeyScope::bits(ctx)==0x92);
        assert(ctx[0x171]==(accept?1:0));assert(headwear_clip::field<uint64_t>(ctx,0x128)==0x12345678&&headwear_clip::field<uint32_t>(ctx,0x130)==0x34567890);};
    arm();run(true); // exact scene depth, native current-only palette
    fp::hideFrame=38;g_zPhase=0;run(true); // Shared simulation sample 40.
    ++tick;g_zPhase=1;arm();run(true); // Right render 41 is still that sample.
    g_zPhase=-1;run(false); // Real previous AER/AFW sample is too old.
    --tick;fp::hideFrame=tick;arm();run(true);
    headwear_clip::bound={};expectedBit=0x10;headwear_clip::draw(renderer,ctx,record);
    assert(ctx[0x171]==0&&headwear_clip::KeyScope::bits(ctx)==0x92); // following ordinary draw consumes restored dirty state
    arm();
    nested=true;run(true); // unknown nested draw and different context keep normal clipping
    headwear_clip::bound={};run(false);arm();
    put(attachment,0x18,shadow);run(false);put(attachment,0x18,depth); // same-size shadow is still another resource
    put(ctx,0x2a60,g_base+GV_RVA(0x1edc030)+8);run(false);put(ctx,0x2a60,g_base+GV_RVA(0x1edc030));
    put(target,0x620,-1);run(false);put(target,0x620,8);run(false);put(target,0x620,1);
    put(binding,0x68,fp::hero+8);run(false);put(binding,0x68,fp::hero);
    put(mesh,0x50,uint64_t(0x1111));run(false);put(mesh,0x50,headwear_ids::keys[0]);
    put(palette,0,uintptr_t(0x100008));run(false);put(palette,0,uintptr_t(0x100000));
    ++tick;run(false);--tick;++g_renderEpoch;run(false);--g_renderEpoch;++fp::rigEpoch;run(false);--fp::rigEpoch;
    fp::hidden=false;run(false);fp::hidden=true;g_playFlat=true;run(false);g_playFlat=false;g_cfg.xr=0;run(false);g_cfg.xr=4;
    headwear::on=0;run(false);headwear::on=1;headwear_clip::installed=false;run(false);headwear_clip::installed=true;
    // A refused ordinary draw owns no bit: native changes remain native.
    headwear_clip::bound={};reset();expectedBit=0x10;changeNativeBit=true;headwear_clip::draw(renderer,ctx,record);
    assert((headwear_clip::KeyScope::bits(ctx)&0x10)==0);changeNativeBit=false;
    // Initially disabled native clipping must remain disabled without a dirty write.
    arm();reset();put(ctx,0x10,2u);ctx[0x171]=1;expectedBit=0;headwear_clip::draw(renderer,ctx,record);
    assert(headwear_clip::KeyScope::bits(ctx)==0x82&&ctx[0x171]==0);
    VirtualFree(g_base,0,MEM_RELEASE);
    std::printf("headwear near-clip actual scope: %u draws, exact scene-depth/owner/palette identity, stale/flat/shadow controls, nested restore and cache ownership PASS\n",nativeCalls);
}
