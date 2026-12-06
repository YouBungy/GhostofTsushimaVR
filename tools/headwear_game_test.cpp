// Exercise the actual integration include with private native-call stubs. No
// game, runtime, simulator, settings file or installed binary is touched.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <cassert>
#include <cstdarg>
#include "../mod/src/headwear_ids.h"
#include "../mod/src/headwear_runtime.h"
#include "../mod/src/headwear_motion.h"
using u8=uint8_t;using u32=uint32_t;using u64=uint64_t;
static u8 *g_base;static wchar_t g_dir[MAX_PATH]{};
static bool g_playFlat=false;
static struct {int xr=4;float unitsPerM=100;}g_cfg;
static std::atomic<u32> g_renderEpoch{1};static u32 tick=10;
static std::atomic<int> g_zPhase{-1};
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
static bool failAllocate=false,expectOverride=false,expectHistory=true,expectClip=true;
static u8 extraFlags=0;static unsigned char movingFlag=1;static void *drawContext=nullptr;
static u8 motionConstants[0x94];
alignas(16)static u8 temp[16][1024*48]{};
static float uploaded[2][36]{};
static void *allocate(unsigned n,unsigned alignment){assert(n==144&&alignment==16);++allocations;return failAllocate?nullptr:temp[allocations%16];}
static void *initialize(void *p,unsigned type){assert(type==8);memset(p,0,32);return p;}
static void create(void *p,const void *data,unsigned stride,unsigned count,unsigned flags){
    assert(stride==48&&count==3&&flags==12);memcpy(uploaded[created%2],data,144);
    *(uintptr_t*)p=0x10000+(++created);
}
// 7E2750(flags=12) selects transient buffers (handle flag 0x100), and
// 7E1FF0 allocates a frame descriptor rather than a persistent cached slot.
// Expire the descriptor at each render, including the same-pose right eye.
static bool transientDescriptors=false; // passive-probe fixture also reuses these stubs
static int descriptor(void *p){return int((transientDescriptors?(tick<<16):0)|(*(uintptr_t*)p&0xffff));}
static void retire(void *p){assert(*(uintptr_t*)p);++retired;memset(p,0,32);}
static uintptr_t bind(void*,void *renderer,void *bp,void *extra,void*,void*,unsigned char moving,const float*){
    ++bound;const auto b=(u8*)bp;
    const auto cur=*(u8**)(b+8),prev=*(u8**)(b+16);
    const bool current=moving&&!(extra&&(*(u8*)extra&2));
    const int currentDescriptor=current?headwear::scope.select(*(uintptr_t*)(cur+8),0xaad536):-1;
    if((currentDescriptor>=0)!=expectOverride)std::fprintf(stderr,"hat draw mismatch at render %u phase %d\n",tick,g_zPhase.load());
    assert((currentDescriptor>=0)==expectOverride);
    if(expectOverride)assert(unsigned(currentDescriptor)>>16==tick);
    if(expectHistory){
        const bool fallback=(*(unsigned*)((u8*)renderer+0x1c0)!=0x14)&&(b[0x38]&0x10);
        const int previousDescriptor=headwear::scope.select(*(uintptr_t*)((fallback?cur:prev)+8),0xaad57c);
        assert((previousDescriptor>=0)==expectOverride);
        if(expectOverride)assert(unsigned(previousDescriptor)>>16==tick);
    }
    else assert(headwear::scope.previousDescriptor<0);
    memset(motionConstants,0x6d,sizeof motionConstants);
    headwear_motion::capture.observe(motionConstants,sizeof motionConstants,true,0xaad640);
    return 12345;
}
static void jump(unsigned rva,void *fn){
    u8 code[]={0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0};memcpy(code+2,&fn,8);memcpy(g_base+rva,code,sizeof code);
}
template<class T>static void put(u8 *p,unsigned off,T value){memcpy(p+off,&value,sizeof value);}
static void identity(float *m){memset(m,0,64);m[0]=m[5]=m[10]=m[15]=1;}
int main(){
    transientDescriptors=true;
    g_base=(u8*)VirtualAlloc(nullptr,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);assert(g_base);
    jump(0x4da5f0,(void*)allocate);jump(0x7e1e80,(void*)initialize);jump(0x7e2750,(void*)create);jump(0x7e1f30,(void*)retire);
    DWORD old;assert(VirtualProtect(g_base,0x800000,PAGE_EXECUTE_READ,&old));FlushInstructionCache(GetCurrentProcess(),g_base,0x800000);
    headwear::originalBind=bind;headwear::originalDescriptor=descriptor;
    alignas(16)u8 instance[0x668]{},templ[0xb0]{},binding[0x80]{},pal[2][0x60]{},part[0x20]{},mesh[0x58]{},renderer[0x200]{};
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
        headwear::before((uintptr_t)fp::hero,pose,3,0,1,indices,2,false,fp::rigEpoch.load(),tick,g_renderEpoch.load());
        for(unsigned j=1;j<3;++j){memset(pose+j*16,0,48);pose[j*16+14]=100;}
        headwear::after((uintptr_t)fp::hero,pose,fp::rigEpoch.load(),tick);
        float head[16];identity(head);head[14]=120;const float zero[3]{};
        headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),g_zPhase.load(),head,zero,zero);
    };
    auto draw=[&]{
        float before[48];memcpy(before,pose,sizeof pose);u8 original[0x80];memcpy(original,binding,128);
        assert(headwear::bind(drawContext,renderer,binding,&extraFlags,part,mesh,movingFlag,nullptr)==12345);
        assert(!memcmp(before,pose,sizeof pose)&&!memcmp(original,binding,128));
        assert(headwear::scope.current==0&&!headwear::binding);
        assert(!headwear_motion::capture.armed&&!headwear_motion::capture.block);
        if(expectOverride&&expectHistory&&expectClip){
            const auto matrix=(const float*)(motionConstants+0x64);
            for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)assert(matrix[r*4+c]==float(r==c));
            for(unsigned k=0;k<0x64;++k)assert(motionConstants[k]==0x6d);
        }else for(auto c:motionConstants)assert(c==0x6d);
        assert((headwear_clip::bound.owner!=0)==(expectOverride&&expectClip));
        if(expectOverride&&expectClip)assert(headwear_clip::bound.mesh==(uintptr_t)mesh&&headwear_clip::bound.binding==(uintptr_t)binding&&
            headwear_clip::bound.current==*(uintptr_t*)(binding+8)&&headwear_clip::bound.frame==tick);
    };
    prepare();put(binding,8,pal[0]);put(binding,16,pal[1]);expectOverride=true;draw();assert(created==1);
    ++tick;prepare();put(binding,8,pal[1]);put(binding,16,pal[0]);expectOverride=true;draw();
    assert(created==3&&retired==1&&uploaded[0][23]==120&&uploaded[1][23]==120);
    draw();assert(created==3); // Multiple passes within this render reuse its allocation.
    renderer[0x21]=0;expectHistory=false;draw();assert(created==3);
    renderer[0x21]=0x40;expectHistory=true;draw();assert(created==3); // complete pair serves both native uses
    put(mesh,0x50,uint64_t(0x77d44908111fc626ULL));expectOverride=false;draw();assert(created==3);
    put(mesh,0x50,headwear_ids::keys[0]);fp::visible=false;draw();fp::visible=true;
    headwear::on=0;draw();headwear::on=1;
    ++tick;prepare();put(binding,8,pal[0]);put(binding,16,pal[1]);failAllocate=true;draw();
    assert(retired==3&&created==3);failAllocate=false;expectOverride=true;draw();assert(created==5);
    ++g_renderEpoch;++tick;prepare();draw();assert(created==6); // new epoch: current fallback, never stale history
    ++fp::rigEpoch;++tick;prepare();draw();assert(created==7);
    // Native AAD450 does not fetch history without renderer+21 bit40. A
    // current-only pass must not depend on the absent previous pose palette.
    for(auto &bank:headwear::palettes)for(auto &p:bank)p={};
    for(auto &bank:headwear::gpu)for(auto &p:bank)headwear::retire(p);
    renderer[0x21]=0;expectHistory=false;expectOverride=true;
    put(binding,16,(u8*)nullptr); // cold start: no previous identity and no populated cache slots
    const unsigned beforeCurrentOnly=created;draw();assert(created==beforeCurrentOnly+1);
    draw();assert(created==beforeCurrentOnly+1); // same current-only pass reuses resource
    put(binding,16,pal[1]);
    renderer[0x21]=0x40;expectHistory=true;draw();
    assert(created==beforeCurrentOnly+2); // own first-sample fallback, no foreign native history
    renderer[0x21]=0;expectHistory=false;expectOverride=true;
    put(binding,16,(u8*)nullptr);draw(); // previous pointer is unused by this native path
    put(binding,16,pal[1]);renderer[0x21]=0x40;expectHistory=true;draw();
    put(pal[1],0,(float*)nullptr);expectHistory=false;expectOverride=true;draw(); // native empty-history fallback
    put(pal[1],0,nativeCpu[1]);expectHistory=true;draw();
    binding[0x38]=0x10;expectOverride=true;draw(); // native motion uses current; missing old rows cannot hide the hat
    for(unsigned r=0;r<3;++r)assert(((float*)(motionConstants+0x64))[r*4+3]==0);
    put(renderer,0x1c0,unsigned(0x14));draw(); // identical first-sample fallback in velocity pass
    put(renderer,0x1c0,unsigned(0));binding[0x38]=0;
    // Native same-frame re-entry retains this tick's palettes but increments
    // frameCtr for the right render. History from the preceding simulation
    // is TWO render IDs behind the left and THREE behind the right.
    for(auto &bank:headwear::gpu)for(auto &p:bank)headwear::retire(p);
    for(auto &bank:headwear::palettes)for(auto &p:bank)p={};
    tick=40;g_zPhase=0;prepare();renderer[0x21]=0;
    put(binding,8,pal[0]);put(binding,16,pal[1]);expectHistory=false;expectOverride=true;draw();
    // Both eyes need their own prior render, even though the native animation
    // palette identity is shared. Different gather origins must not mix.
    tick=41;g_zPhase=1;
    float laterHead[16];identity(laterHead);laterHead[14]=120;
    const float noOffset[3]{},rightOrigin[3]={0,6.4f,0};
    headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),1,laterHead,rightOrigin,noOffset);
    draw();assert(std::fabs(uploaded[(created-1)%2][7]+6.4f)<.0001f);
    // Animation can retain its preceding simulation pose. The left render
    // accepts age two; the right render of this SAME sample must accept it
    // too, rather than treating its extra render ID as another animation tick.
    tick=42;g_zPhase=0; // First-person and pose were both published at 40.
    assert(fp::hideFrame==40);
    headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),0,laterHead,noOffset,noOffset);
    renderer[0x21]=0x40;put(binding,8,pal[1]);put(binding,16,pal[0]);
    expectHistory=true;draw();const unsigned pairedCreated=created;
    float leftGeometry[36];memcpy(leftGeometry,uploaded[(created-2)%2],sizeof leftGeometry);
    tick=43;g_zPhase=1;
    // Same HMD world pose, different renderer origin: the reconstructed world
    // vertex must agree, not the raw camera-relative rows. The former test
    // incorrectly required identical rows even after changing the camera.
    headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),1,laterHead,rightOrigin,noOffset);
    ((float*)(pal[1]+0x10))[12]=35;
    draw();assert(created==pairedCreated+2);
    const unsigned now=(created-2)%2;
    for(unsigned j=0;j<3;++j)for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c){
        const unsigned k=j*12+r*4+c;
        assert(std::fabs(uploaded[now][k]+(c==3?rightOrigin[r]:0)-leftGeometry[k])<.0001f);
    }
    // Right previous and current origins match. Borrowing left history would
    // incorrectly inject 6.4 cm into the motion vector transform.
    for(unsigned r=0;r<3;++r)assert(std::fabs(((float*)(motionConstants+0x64))[r*4+3])<.0001f);
    draw();assert(created==pairedCreated+2); // second-eye passes can reuse their own allocation
    assert(headwear_clip::bound.frame==43); // near-clip scope still uses the actual draw ID
    // A later camera pass can rebase both head and origin in this render. Its
    // screen-space hat stays put, but previous-origin motion must update. A
    // shadow pass must not lock the colour pass to its earlier origin.
    float shiftedOrigin[3]={12,6.4f,0};laterHead[12]=12;
    headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),1,laterHead,shiftedOrigin,noOffset);
    draw();assert(created==pairedCreated+4);
    for(unsigned j=0;j<3;++j)for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c){
        const unsigned k=j*12+r*4+c;
        assert(std::fabs(uploaded[(created-2)%2][k]+(c==3?rightOrigin[r]:0)-leftGeometry[k])<.0001f);
    }
    assert(std::fabs(((float*)(motionConstants+0x64))[3]+12)<.0001f);
    // Independent AER/AFW render samples must update instead of inheriting the
    // native pair lock. An actual translation changes only the rebase applied
    // to the previous headset-owned palette, not an animated-root transform.
    tick=44;g_zPhase=-1;prepare();put(binding,8,pal[0]);put(binding,16,pal[1]);
    // A rendering-mode switch cannot use another eye's private history.
    expectOverride=true;draw(); // first sample of independent route is visible, without borrowing native-eye history
    tick=45;prepare();put(binding,8,pal[1]);put(binding,16,pal[0]);expectOverride=true;
    const float movingOrigin[3]={3,-2,5};laterHead[12]=7;laterHead[14]=120;
    headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),-1,laterHead,movingOrigin,noOffset);
    draw();
    for(unsigned r=0;r<3;++r)assert(std::fabs(((float*)(motionConstants+0x64))[r*4+3]+movingOrigin[r])<.0001f);
    assert(std::fabs(uploaded[(created-2)%2][3]-4)<.0001f);
    // A cut/recenter cannot borrow the retained head even with the same pointers.
    ++g_renderEpoch;expectOverride=false;draw();
    tick=46;g_zPhase=0;prepare();renderer[0x21]=0;expectHistory=false;
    extraFlags=2;draw(); // actual binder uses pre-skinned vertices, no false clip approval
    extraFlags=0;movingFlag=0;draw();movingFlag=1;
    // Exercise the production binder across same-frame, AER and AFW source
    // schedules. Native animation selects CURRENT as previous even though the
    // headset has translated/rotated. Its old fallback creates screen motion
    // on a head-locked point. The hat must supply its own prior physical eye.
    for(unsigned route=0;route<3;++route){
        for(auto &bank:headwear::gpu)for(auto &p:bank)headwear::retire(p);
        for(auto &bank:headwear::palettes)for(auto &p:bank)p={};
        ++g_renderEpoch;
        float priorHead[2][16]{},priorOrigin[2][3]{};bool havePrior[2]{};
        for(unsigned step=0;step<8;++step){
            const unsigned eye=step%2;tick=100+route*20+step;
            g_zPhase=route==0?int(eye):-1;prepare();
            const unsigned sample=route==0?step/2:step;
            const unsigned cur=sample%2;
            put(binding,8,pal[cur]);put(binding,16,pal[1-cur]);
            renderer[0x21]=0x40;binding[0x38]=0x10;expectHistory=true;expectOverride=true;
            float head[16];identity(head);const float a=.17f*sample,c=std::cos(a),s=std::sin(a);
            head[0]=head[5]=c;head[1]=s;head[4]=-s;head[12]=7.f*sample;head[13]=3.f*sample;head[14]=120;
            const float e=(eye?-3.2f:3.2f);float origin[3];
            for(unsigned k=0;k<3;++k)origin[k]=head[12+k]+head[4+k]*e;
            // Reproduce the owner's -3 cm body-camera setting, without
            // changing the actual HMD or eye camera to hide its effect.
            const float calibration[3]={3,-3,0};
            headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),g_zPhase.load(),head,origin,calibration,int(eye));
            draw();const auto &pair=headwear::gpu[0][0];
            assert(pair.history==havePrior[eye]);
            const float *now=uploaded[(created-(pair.history?2:1))%2];
            // The model point on the authored centreline stays on the
            // centre-head plane, not on the left eye's plane.
            float point[3];for(unsigned k=0;k<3;++k)point[k]=now[k*4]*25+now[k*4+2]*10+now[k*4+3]+origin[k];
            float local[3]{};for(unsigned k=0;k<3;++k)for(unsigned r=0;r<3;++r)local[k]+=head[k*4+r]*(point[r]-head[12+r]);
            assert(std::fabs(local[0]-22)<.0002f&&std::fabs(local[1])<.0002f&&std::fabs(local[2]-10)<.0002f);
            if(pair.history){
                const float *old=uploaded[(created-1)%2],*motion=(float*)(motionConstants+0x64);
                float previousPoint[3],oldLocal[3]{};
                for(unsigned k=0;k<3;++k){
                    const float v=old[k*4]*25+old[k*4+2]*10+old[k*4+3];
                    previousPoint[k]=v+motion[k*4+3]+origin[k];
                    assert(std::fabs(motion[k*4+3]-(priorOrigin[eye][k]-origin[k]))<.0002f);
                }
                for(unsigned k=0;k<3;++k)for(unsigned r=0;r<3;++r)oldLocal[k]+=priorHead[eye][k*4+r]*(previousPoint[r]-priorHead[eye][12+r]);
                for(unsigned k=0;k<3;++k)assert(std::fabs(oldLocal[k]-local[k])<.0002f);
                // Current and previous view projections produce the same
                // pixel for an attached point (unjittered). Using CURRENT
                // geometry as previous fails this when the head moves.
                assert(std::fabs((oldLocal[1]-e)/oldLocal[0]-(local[1]-e)/local[0])<.00002f);
                assert(std::fabs(oldLocal[2]/oldLocal[0]-local[2]/local[0])<.00002f);
            }
            memcpy(priorHead[eye],head,64);memcpy(priorOrigin[eye],origin,12);havePrior[eye]=true;
        }
    }
    // Restore current-only conditions for independent shadow ownership checks.
    ++tick;prepare();renderer[0x21]=0;expectHistory=false;expectOverride=false;binding[0x38]=0;
    // Face/hair/mask palettes are private to depth-only orthographic views.
    // Same mesh in scene color is left head-hidden; arms stay on native rows.
    alignas(16)u8 shadowCtx[0x2a68]{},shadowView[8]{},shadowCamera[0x668]{},attachment[0x20]{};
    put(shadowCtx,0x2a60,shadowView);put(shadowView,0,shadowCamera);put(shadowCamera,0x660,int(1));
    put(shadowCtx,0x308,attachment);put(attachment,0x18,uintptr_t(0x112233));
    // A later shadow pass can refresh the camera in the same sample. Its
    // geometry is valid for shadows, never for the previous scene colour.
    put(mesh,0x50,headwear_ids::keys[0]);renderer[0x21]=0x40;
    expectHistory=true;expectOverride=true;expectClip=true;g_zPhase=-1;
    ++g_renderEpoch;tick=400;prepare();
    float first[16];identity(first);first[12]=28;
    float shadow[16];identity(shadow);shadow[12]=11;
    float sceneOrigin[3]={1,0,0},lightOrigin[3]={8,0,0},zero[3]{};
    headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),-1,first,sceneOrigin,zero,0);
    drawContext=nullptr;draw();
    const float firstSceneX=uploaded[(created-1)%2][3]+sceneOrigin[0];
    headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),-1,shadow,lightOrigin,zero,0);
    drawContext=shadowCtx;draw();
    tick+=2;prepare(); // Same physical eye in AER.
    headwear::publishView((uintptr_t)fp::hero,fp::rigEpoch.load(),tick,g_renderEpoch.load(),-1,first,sceneOrigin,zero,0);
    drawContext=nullptr;draw();
    assert(headwear::gpu[0][0].history);
    const float previousX=uploaded[(created-1)%2][3]+((float*)(motionConstants+0x64))[3]+sceneOrigin[0];
    assert(std::fabs(previousX-firstSceneX)<.0001f);
    renderer[0x21]=0;expectHistory=false;expectOverride=false;
    put(mesh,0x50,headwear_ids::shadowKeys[0]);draw();
    drawContext=shadowCtx;expectOverride=true;expectClip=false;draw();
    put(shadowCtx,0x2c8,attachment);expectOverride=false;draw(); // color must never unhide the face
    put(shadowCtx,0x2c8,(u8*)nullptr);put(shadowCamera,0x660,int(2));draw(); // unknown perspective view refused
    for(auto &bank:headwear::gpu)for(auto &p:bank)headwear::retire(p);
    assert(retired==created);VirtualFree(g_base,0,MEM_RELEASE);
    std::puts("headwear integration: hat-only binder, unchanged pose/binding, current-only and required paired history, allocation failure, loads PASS");
}
