// Execute ONLY the verified 0xAAD450 binder, 0x9D7AE0 history predicate and
// constants, with private stubs for their dependencies. Never starts a game.
// The game executable is optional local test input, not redistributed code.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <fstream>
#include <atomic>
#include "../mod/src/headwear_motion.h"
#include "../mod/src/headwear_runtime.h"
#include "../mod/src/fingers.h"
using u8=uint8_t;
static u8 *base;
alignas(16)static u8 constants[0x94];
static unsigned allocations=0;
static uintptr_t lastDescriptor=0;
static headwear_runtime::Scope privateScope;
static int lastDescriptorValue=0;
static int desc(void *handle){
    const auto caller=uintptr_t(__builtin_return_address(0))-uintptr_t(base);
    const int chosen=privateScope.select((uintptr_t)handle,caller),value=chosen>=0?chosen:7;
    if(caller==GV_RVA(0xaad57c)){lastDescriptor=(uintptr_t)handle;lastDescriptorValue=value;}return value;
}
static int part(void*,void*){return 3;}
static int optionOff(void*){return 0;}
static void *allocate(void*,uint64_t size){
    if(size!=sizeof constants)std::abort();++allocations;
    headwear_motion::capture.observe(constants,size,true,uintptr_t(__builtin_return_address(0))-uintptr_t(base));
    return constants;
}
static int bindConstants(void*,void *p){if(p!=constants)std::abort();return 13;}
#ifdef GOTVR_TEST_UPLOAD_HEADER
using u64=uint64_t;using u32=uint32_t;
static u8 *&g_base=base;
static u8 *oFalloc(u8*,u64 n){if(n!=sizeof constants)std::abort();++allocations;return constants;}
static bool tl_p25Gate=false;static u8 *tl_p25Block=nullptr;
static std::atomic<int> g_ptclScan{0};static std::atomic<u32> ptN{0};static int tl_ptclPass=-1;
struct PtAl{u8 *p;u32 sz;int pass;u8 *a;};static PtAl ptAl[8192];
#include GOTVR_TEST_UPLOAD_HEADER
#endif
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
template<class T>static void put(u8 *p,unsigned offset,T v){std::memcpy(p+offset,&v,sizeof v);}
static void identity(float *m){std::memset(m,0,64);m[0]=m[5]=m[10]=m[15]=1;}
// These additional addresses belong only to the fixture. Each is the target of
// a call or data operand in a verified copy of the binder or its predicate.
static unsigned fixtureRva(unsigned june){
    if(!game_layout::updated)return june;
    if(const auto mapped=game_layout::currentRva(june))return mapped;
    switch(june){
        case 0x9d7ae0:return 0x9d7fd0;
        case 0x121d6a0:return 0x122f950;
        case 0x121d6b0:return 0x122f960;
        case 0x121d6c0:return 0x122f970;
        case 0x121d6d0:return 0x122f980;
        case 0x121d730:return 0x122f9e0;
        case 0x10fb0d0:return 0x110d0d0;
        case 0x9d8280:return 0x9d8770;
        case 0x7e0a70:return 0x7e0ee0;
        case 0x4d5070:return 0x4d4e70;
        case 0x4d4f30:return 0x4d4d30;
        case 0x4d4fa0:return 0x4d4da0;
        case 0x4d4df0:return 0x4d4bf0;
        case 0x4f9bd0:return 0x4f99d0;
        default:std::abort();
    }
}
static void stub(unsigned offset,void *fn){u8 code[]={0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0};std::memcpy(code+2,&fn,8);std::memcpy(base+offset,code,sizeof code);}
int main(int argc,char **argv){
    check(argc==2,"supply the verified executable as read-only input");
    std::ifstream file(argv[1],std::ios::binary);std::vector<u8> data((std::istreambuf_iterator<char>(file)),{});
    check(data.size()>0x1000,"executable read");
    auto *dos=reinterpret_cast<IMAGE_DOS_HEADER*>(data.data());
    auto *nt=reinterpret_cast<IMAGE_NT_HEADERS64*>(data.data()+dos->e_lfanew);
    const auto expected=game_layout::updated?game_builds::november2026.stamp:game_builds::june2026.stamp;
    check(nt->Signature==IMAGE_NT_SIGNATURE&&nt->FileHeader.TimeDateStamp==expected,"fixture uses the verified executable's layout");
    auto read=[&](unsigned rva,unsigned size){
        auto *section=IMAGE_FIRST_SECTION(nt);
        for(unsigned n=0;n<nt->FileHeader.NumberOfSections;++n,++section)
            if(rva>=section->VirtualAddress&&rva+size<=section->VirtualAddress+section->SizeOfRawData){
                const size_t offset=section->PointerToRawData+rva-section->VirtualAddress;
                check(offset+size<=data.size(),"bounded section read");return data.data()+offset;
            }
        std::abort();
    };
    base=(u8*)VirtualAlloc(nullptr,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);check(base,"allocate isolated binder");
    auto copyImage=[&](unsigned june,unsigned size){const auto rva=fixtureRva(june);std::memcpy(base+rva,read(rva,size),size);};
    copyImage(0xaad450,0x5af);
    copyImage(0x9d7ae0,0x10b);
    for(unsigned rva:{0x121d6a0u,0x121d6b0u,0x121d6c0u,0x121d6d0u,0x121d730u,0x10fb0d0u})copyImage(rva,16);
    stub(fixtureRva(0x9d8280),(void*)part);stub(GV_RVA(0x7e1ff0),(void*)desc);stub(fixtureRva(0x7e0a70),(void*)desc);
    for(unsigned rva:{0x4d5070u,0x4d4f30u,0x4d4fa0u,0x4d4df0u})stub(fixtureRva(rva),(void*)optionOff);
    stub(GV_RVA(0x4f5b30),(void*)allocate);stub(fixtureRva(0x4f9bd0),(void*)bindConstants);
#ifdef GOTVR_TEST_UPLOAD_HEADER
    stub(GV_RVA(0x4f5b30),(void*)hFalloc);
#endif
    alignas(16)u8 renderer[0x200]{},ctx[0x2400]{},binding[0x80]{},mesh[0xa0]{},meta[0x80]{},hero[0x600]{},camera[0x600]{},pal[2][0x50]{};
    const char zero=0;float origin[3]{};
    put(base,GV_RVA(0x1edbcc0),camera);put(renderer,0x10,meta);put(meta,0x78,&zero);renderer[0x21]=0x40;
    put(mesh,0x68,uintptr_t(0x123400));put(binding,8,pal[0]);put(binding,16,pal[1]);put(binding,0x68,hero);
    binding[0x38]=0x8; // actual native predicate authorizes previous geometry
    for(unsigned p=0;p<2;++p){put(pal[p],0,uintptr_t(1));put(pal[p],8,uintptr_t(0x432100+p*0x100));}
    DWORD old;check(VirtualProtect(base,0x1000000,PAGE_EXECUTE_READ,&old),"binder executable, globals remain private writable");
    FlushInstructionCache(GetCurrentProcess(),base,0x1000000);
    auto binder=reinterpret_cast<uintptr_t(*)(void*,void*,void*,void*,void*,void*,unsigned char,const float*)>(base+GV_RVA(0xaad450));
    unsigned exposed=0;
    for(unsigned axis=0;axis<3;++axis)for(unsigned e=0;e<2;++e){
        float world[16];identity(world);const unsigned a=(axis+1)%3,b=(axis+2)%3;
        const float angle=.25f+e*.04f,c=std::cos(angle),s=std::sin(angle);
        world[a*4+a]=world[b*4+b]=c;world[a*4+b]=s;world[b*4+a]=-s;
        world[12]=24;world[13]=-18;world[14]=7;std::memcpy(pal[1]+0x10,world,64);
        float native[16];identity(native);native[12]=41;native[13]=14;native[14]=-3;
        std::memcpy(hero+0x190,native,48);std::memcpy(hero+0x570,native+12,12);
        const float cameraOrigin[3]={10.f+e*6.4f,7,11};std::memcpy(camera+0x550,cameraOrigin,12);
        float prevNow[16];std::memcpy(prevNow,native,64);for(unsigned r=0;r<3;++r)prevNow[12+r]-=cameraOrigin[r];
        fing::Aff inverse;check(fing::inv(fing::fromPose(world),inverse),"previous world invertible");
        const auto expected=fing::mul(fing::fromPose(prevNow),inverse);
        headwear_motion::capture={true};binder(ctx,renderer,binding,nullptr,nullptr,mesh,1,origin);
        check(allocations==axis*2+e+1&&headwear_motion::capture.block==constants,"native allocation observed once");
        const auto actual=fing::fromRows34((float*)(constants+0x64));
        for(unsigned r=0;r<3;++r){for(unsigned k=0;k<3;++k)check(std::fabs(actual.R[r*3+k]-expected.R[r*3+k])<.0001f,"actual binder rotation matches native world correction");check(std::fabs(actual.t[r]-expected.t[r])<.0001f,"actual binder translation matches native world correction");}
        const float oldGather[3]={-8,2,1},newGather[3]={-5+e*6.4f,4,3};
        bool differs=false;for(unsigned r=0;r<3;++r)differs|=std::fabs(actual.t[r]-(oldGather[r]-newGather[r]))>.01f;
        exposed+=differs;
        u8 before[0x94];std::memcpy(before,constants,sizeof before);
        check(headwear_motion::capture.finish(true,2,oldGather,newGather,false),"apply hat-only correction after native copy");
        check(!std::memcmp(before,constants,0x64),"all other draw constants unchanged");
        const auto corrected=fing::fromRows34((float*)(constants+0x64));
        for(unsigned r=0;r<3;++r){for(unsigned k=0;k<3;++k)check(corrected.R[r*3+k]==float(r==k),"no animated-root rotation added to headset history");check(std::fabs(corrected.t[r]-(oldGather[r]-newGather[r]))<.00001f,"only camera-origin rebasing remains");}
    }
    check(exposed==6,"old binder incorrectly moves attached history in both eyes on all axes");
    for(unsigned pass:{0u,0x14u}){
        binding[0x38]=0x18;put(renderer,0x1c0,pass);
        headwear_motion::capture={true};binder(ctx,renderer,binding,nullptr,nullptr,mesh,1,origin);
        const bool selectedPrevious=lastDescriptor==*(uintptr_t*)(pal[1]+8);
        check(selectedPrevious==(pass==0x14),"real native predicate/pass selects current fallback or previous palette");
        check(selectedPrevious==headwear_runtime::previousPaletteRequired(true,true,pass,binding[0x38]),"private admission agrees with real native consumer");
    }
    // The real native binder's current fallback cannot represent a headset
    // attachment that moved independently of native animation. Intercept the
    // exact descriptor read, not the renderer's animation flags or its binding.
    put(renderer,0x1c0,unsigned(0));binding[0x38]=0x18;
    privateScope={*(uintptr_t*)(pal[0]+8),*(uintptr_t*)(pal[1]+8),17,18,true};
    headwear_motion::capture={true};binder(ctx,renderer,binding,nullptr,nullptr,mesh,1,origin);
    check(lastDescriptor==*(uintptr_t*)(pal[0]+8),"native code really selected CURRENT geometry for its history read");
    check(lastDescriptorValue==18&&privateScope.previousRead==2,"that native read consumed the hat's previous physical-eye descriptor");
    const float priorEye[3]={10,20,30},nowEye[3]={14,19,32};
    check(headwear_motion::capture.finish(privateScope.currentRead,privateScope.previousRead,priorEye,nowEye,false),"actual native block receives attachment history origin correction");
    for(unsigned r=0;r<3;++r)check(((float*)(constants+0x64))[r*4+3]==priorEye[r]-nowEye[r],"real binder preserves previous hat placement across translated render origins");
    privateScope={};
    const float p[3]={1,2,3},q[3]={3,4,5};u8 keep[0x94];std::memcpy(keep,constants,sizeof keep);
    check(!headwear_motion::capture.finish(true,2,p,q,true)&&!std::memcmp(keep,constants,sizeof keep),"native identity mode retained");
    check(headwear_motion::capture.finish(true,1,p,q,false),"native current-palette fallback supported");
    for(unsigned r=0;r<3;++r)check(((float*)(constants+0x64))[r*4+3]==0,"current fallback has no previous-origin shift");
    auto isolated=headwear_motion::capture;isolated.observe(constants,0x94,true,GV_RVA(0xaad640));
    check(!isolated.finish(true,2,p,q,false),"duplicate allocations fail closed");
    check(!headwear_motion::Capture{}.finish(true,2,p,q,false),"unrelated draws untouched");
    VirtualFree(base,0,MEM_RELEASE);std::puts("headwear native binder: six old-motion failures reproduced; corrected origin-only history, current fallback and unrelated constants PASS");
}
