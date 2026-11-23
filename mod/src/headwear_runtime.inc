// Included after fp. Native entry points are restricted to the SHA-checked game.
// AAD450 consumes the binding synchronously; 59F720, which retains it for skin
// workers, is deliberately NOT intercepted or given any private binding.
#include "headwear_clip.inc"
namespace headwear {
static SRWLOCK lock=SRWLOCK_INIT;
static headwear_pose::Saved latest;
static uint32_t latestRenderEpoch=0;
static headwear_runtime::Pose poses[2];
static headwear_runtime::Palette palettes[4];
static float offsetCm=0;
using Bind=uintptr_t(*)(void*,void*,void*,void*,void*,void*,unsigned char,const float*);
using Descriptor=int(*)(void*);
static Bind originalBind=nullptr;
static Descriptor originalDescriptor=nullptr;
static void (*descriptorObserver)(void*,int,uintptr_t)=nullptr;
static thread_local headwear_runtime::Scope scope;
static thread_local bool binding=false;
struct GpuPair {
    uintptr_t owner=0,native[2]{};uint64_t epoch=0;uint32_t frame=0,renderEpoch=0;
    bool ready=false,history=false,created[2]{};int descriptor[2]{-1,-1};
    uintptr_t source[2]{};float world[2][16]{};
    alignas(16) u8 handle[2][0x20]{};
};
static GpuPair gpu[2];
static std::atomic<u64> drawn{0},unavailable{0};

static void before(uintptr_t owner,float *pose,unsigned count,unsigned neck,const uint16_t *indices,
                   unsigned n,bool copied,uint64_t epoch,uint32_t frame,uint32_t renderEpoch){
    if(!on.load(std::memory_order_relaxed)||count>headwear_pose::capacity||neck>=count)return;
    AcquireSRWLockExclusive(&lock);
    if(latestRenderEpoch!=renderEpoch){latest.reset();latestRenderEpoch=renderEpoch;}
    auto *p=&poses[0];
    if(p->buffer!=(uintptr_t)pose&&poses[1].buffer==(uintptr_t)pose)p=&poses[1];
    else if(p->buffer!=(uintptr_t)pose&&p->ready)p=&poses[1];
    p->ready=false;p->owner=owner;p->buffer=(uintptr_t)pose;p->epoch=epoch;
    p->frame=frame;p->renderEpoch=renderEpoch;p->count=count;
    uint16_t selected[headwear_pose::capacity];unsigned used=0;
    for(unsigned i=0;i<n&&i<headwear_pose::capacity;++i)
        if(indices[i]<count&&indices[i]!=neck)selected[used++]=indices[i];
    if(latest.capture(owner,epoch,pose,count,neck,selected,used,copied))p->head=latest;
    else p->head.reset();
    ReleaseSRWLockExclusive(&lock);
}
static void after(uintptr_t owner,const float *pose,uint64_t epoch,uint32_t frame){
    if(!on.load(std::memory_order_relaxed))return;
    AcquireSRWLockExclusive(&lock);
    for(auto &p:poses)if(p.owner==owner&&p.buffer==(uintptr_t)pose&&p.epoch==epoch&&p.frame==frame&&p.head.have){
        memcpy(p.final,pose,p.count*64);p.ready=true;break;
    }
    ReleaseSRWLockExclusive(&lock);
}
static void retire(GpuPair &p){
    for(unsigned i=0;i<2;++i)if(p.created[i])
        ((void(*)(void*))(g_base+0x7e1f30))(p.handle[i]);
    p={};
}
static bool create(GpuPair &p,unsigned eye,const headwear_runtime::Palette &v){
    // Follow native 9D947C..9D950E: copy into the frame allocator, create a
    // transient structured buffer, obtain its descriptor, retire via the engine.
    void *data=((void*(*)(unsigned,unsigned))(g_base+0x4da5f0))(v.count*48,16);
    if(!data)return false;memcpy(data,v.rows,v.count*48);
    ((void*(*)(void*,unsigned))(g_base+0x7e1e80))(p.handle[eye],8);p.created[eye]=true;
    ((void(*)(void*,const void*,unsigned,unsigned,unsigned))(g_base+0x7e2750))(p.handle[eye],data,48,v.count,12);
    if(!*(void**)p.handle[eye])return false;
    p.descriptor[eye]=originalDescriptor(p.handle[eye]);return p.descriptor[eye]>=0;
}
static int descriptor(void *handle){
    const uintptr_t caller=(uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base;
    const int replacement=scope.select((uintptr_t)handle,caller);
    const int value=replacement>=0?replacement:originalDescriptor(handle);
    if(descriptorObserver)descriptorObserver(handle,value,caller);
    return value;
}
static uintptr_t bind(void *ctx,void *renderer,void *bindingPtr,void *extra,void *partPtr,
                      void *meshPtr,unsigned char moving,const float *origin){
    const auto priorBound=headwear_clip::bound;headwear_clip::bound={};
    const auto priorScope=scope;scope={};
    // A nested binder must not inherit the outer hat's descriptor replacements.
    if(binding||!on.load(std::memory_order_relaxed)||g_playFlat||g_cfg.xr!=4){
        const auto result=originalBind(ctx,renderer,bindingPtr,extra,partPtr,meshPtr,moving,origin);
        if(binding)headwear_clip::bound=priorBound;
        scope=priorScope;return result;
    }
    const auto b=(const u8*)bindingPtr,part=(const u8*)partPtr,mesh=(const u8*)meshPtr;
    const auto hero=fp::heroPtr();fp::HidePub hidden{};
    if(!hero||!fp::hideSnapshot(hidden)||hidden.node!=hero||
       uint32_t(frameCtr()-fp::hideFrame.load())>2||!b||!part||!mesh||
       !readable(b,0x80)||!readable(part,8)||!readable(mesh+0x50,8)||
       *(const u8*const*)part!=mesh||!headwear_ids::contains(*(const u64*)(mesh+0x50))||
       *(const u8*const*)(b+0x68)!=hero||
       (*(const u8*const*)(b+0x20)!=hero+0x500&&*(const u8*const*)(b+0x20)!=hero+0x518)){
        const auto result=originalBind(ctx,renderer,bindingPtr,extra,partPtr,meshPtr,moving,origin);
        scope=priorScope;return result;
    }
    binding=true;AcquireSRWLockExclusive(&lock);
    const u32 frame=frameCtr(),renderEpoch=g_renderEpoch.load();const u64 epoch=fp::rigEpoch.load();
    const u8 *native[2]={*(const u8*const*)(b+8),*(const u8*const*)(b+16)};
    const auto render=(const u8*)renderer;
    const bool rendererKnown=render&&readable(render+0x21,1);
    const bool previousKnown=native[1]&&readable(native[1],sizeof(uintptr_t));
    const bool history=headwear_runtime::historyRequired(moving!=0,rendererKnown,
        rendererKnown?render[0x21]:0,previousKnown,previousKnown?*(const uintptr_t*)native[1]:0);
    const auto link=*(const u8*const*)(b+0x20);
    const auto pose=*(const float*const*)(link+8);
    const unsigned count=*(const unsigned*)(link+16);
    headwear_runtime::Palette *current=nullptr,*previous=nullptr;
    GpuPair *pair=&gpu[link==hero+0x518?1:0];
    bool valid=count>0&&count<=headwear_pose::capacity;
    valid=valid&&native[0]&&readable(native[0],0x50);
    if(history)valid=valid&&native[1]&&readable(native[1],0x50);
    const auto selectScope=[&]{
        scope={(uintptr_t)*(void*const*)(native[0]+8),
            history?(uintptr_t)*(void*const*)(native[1]+8):0,pair->descriptor[0],
            history?pair->descriptor[1]:-1};
    };
    if(valid&&pair->ready&&pair->owner==(uintptr_t)hero&&pair->epoch==epoch&&pair->frame==frame&&
       pair->renderEpoch==renderEpoch&&(!history||pair->history)&&pair->native[0]==(uintptr_t)native[0]&&
       pair->source[0]==*(uintptr_t*)native[0]&&!memcmp(pair->world[0],native[0]+0x10,64)&&
       (!history||(pair->native[1]==(uintptr_t)native[1]&&pair->source[1]==*(uintptr_t*)native[1]&&
                   !memcmp(pair->world[1],native[1]+0x10,64)))){
        selectScope();
    }else if(valid){
        retire(*pair);
        for(auto &p:palettes)if(p.matches((uintptr_t)hero,epoch,renderEpoch,(uintptr_t)native[0],
            *(uintptr_t*)native[0],count,offsetCm,g_cfg.unitsPerM)&&p.frame==frame&&
            !memcmp(p.world,native[0]+0x10,64)){current=&p;break;}
        if(!current){
            headwear_runtime::Pose *prepared=nullptr;
            for(auto &p:poses)if(p.ready&&p.owner==(uintptr_t)hero&&p.epoch==epoch&&p.renderEpoch==renderEpoch&&
                p.buffer==(uintptr_t)pose&&p.count==count&&headwear_runtime::fresh(frame,p.frame)){prepared=&p;break;}
            const auto instance=*(const u8*const*)(hero+0x2f8);
            const auto templ=instance&&readable(instance+0x660,8)?*(const u8*const*)(instance+0x660):nullptr;
            const auto inv=templ&&readable(templ+0xa8,8)?*(const float*const*)(templ+0xa8):nullptr;
            if(prepared&&inv&&readable(inv,count*48)){
                // Protect a real native previous identity for a later motion
                // pass. A null unused history pointer must not reserve empty slots.
                for(auto &p:palettes)if(!native[1]||p.native!=(uintptr_t)native[1]){
                    if(p.native==(uintptr_t)native[0]){current=&p;break;}
                    if(!current||!p.ready||p.frame<current->frame)current=&p;
                }
                if(current){
                    current->ready=false;const float zero[3]{};
                    if(prepared->head.build((uintptr_t)hero,epoch,prepared->final,count,inv,
                        (const float*)(native[0]+0x10),zero,offsetCm*.01f,g_cfg.unitsPerM,current->rows)){
                        current->owner=(uintptr_t)hero;current->epoch=epoch;current->frame=frame;current->renderEpoch=renderEpoch;
                        current->native=(uintptr_t)native[0];current->source=*(uintptr_t*)native[0];current->count=count;
                        current->offset=offsetCm;current->units=g_cfg.unitsPerM;memcpy(current->world,native[0]+0x10,64);current->ready=true;
                    }else current=nullptr;
                }
            }
        }
        if(history)for(auto &p:palettes)if(p.matches((uintptr_t)hero,epoch,renderEpoch,(uintptr_t)native[1],
            *(uintptr_t*)native[1],count,offsetCm,g_cfg.unitsPerM)&&!memcmp(p.world,native[1]+0x10,64)){previous=&p;break;}
        if(current&&(!history||(previous&&headwear_runtime::compatible(*current,*previous)))&&
           create(*pair,0,*current)&&(!history||create(*pair,1,*previous))){
            pair->owner=(uintptr_t)hero;pair->epoch=epoch;pair->frame=frame;pair->renderEpoch=renderEpoch;
            pair->history=history;pair->ready=true;
            for(unsigned i=0;i<(history?2u:1u);++i){pair->native[i]=(uintptr_t)native[i];pair->source[i]=*(uintptr_t*)native[i];memcpy(pair->world[i],native[i]+0x10,64);}
            selectScope();
        }else retire(*pair);
    }
    if(scope.currentDescriptor>=0)drawn++;else unavailable++;
    const bool privateCurrent=scope.currentDescriptor>=0;
    const auto result=originalBind(ctx,renderer,bindingPtr,extra,partPtr,meshPtr,moving,origin);
    if(privateCurrent)headwear_clip::bound={(uintptr_t)ctx,(uintptr_t)renderer,(uintptr_t)bindingPtr,
        (uintptr_t)partPtr,(uintptr_t)meshPtr,(uintptr_t)hero,(uintptr_t)native[0],*(uintptr_t*)native[0],epoch,frame,renderEpoch};
    scope=priorScope;ReleaseSRWLockExclusive(&lock);binding=false;return result;
}
static void install(){
    wchar_t ini[MAX_PATH];swprintf(ini,MAX_PATH,L"%ls\\gotvr.ini",g_dir);
    const bool requested=GetPrivateProfileIntW(L"gotvr",L"fp_hat_visible",0,ini)!=0;
    wchar_t value[64];GetPrivateProfileStringW(L"gotvr",L"fp_hat_offset_y_cm",L"0",value,64,ini);
    const float y=(float)wcstod(value,nullptr);offsetCm=std::isfinite(y)?fmaxf(-50.f,fminf(50.f,y)):0;
    bool diagnostic=false;
#if defined(GOTVR_ISOLATED_VR_TEST) || defined(GOTVR_SCRIPTED_OBSERVER)
    diagnostic=true;
#endif
    if(!requested&&!diagnostic)return;
    const u8 ds[]={0x40,0x53,0x48,0x83,0xec,0x50,0x4c,0x8b,0x01,0x48,0x8b,0xd9};
    if(memcmp(g_base+0x7e1ff0,ds,sizeof ds))return;
    auto status=MH_CreateHook(g_base+0x7e1ff0,(void*)descriptor,(void**)&originalDescriptor);
    if(status!=MH_OK)return;
    if(!requested||g_playFlat||g_cfg.xr!=4)return;
    const u8 bs[]={0x48,0x8b,0xc4,0x55,0x41,0x55,0x48,0x8d,0xa8,0x68,0xff,0xff,0xff};
    if(memcmp(g_base+0xaad450,bs,sizeof bs)){logf("HATS: binder signature mismatch; left hidden");return;}
    status=MH_CreateHook(g_base+0xaad450,(void*)bind,(void**)&originalBind);
    on=status==MH_OK;logf("HATS: separate first-person headwear %s; offset %.1f cm; native settings preserved",MH_StatusToString(status),offsetCm);
    if(on.load())headwear_clip::install();
}
}
