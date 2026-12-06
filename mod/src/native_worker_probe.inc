// Observer only. No altered arguments, synchronization, queue ordering, Reflex
// configuration or frame-generation settings. Output is deferred off the worker.
namespace native_worker_probe {
enum Stage { BeginMarker, Execute, Signal, Wait, AppDispatch, Present, EndMarker, Ffx, Stages };
struct Frame {u64 start=0,end=0,ms=0,time[Stages]{};u32 frame=0,tid=0,calls[Stages]{};};
static thread_local Frame current;
static thread_local bool active=false;
static SRWLOCK rowsLock=SRWLOCK_INIT;
static Frame rows[64];static unsigned head=0,tail=0;
static std::atomic<u64> frames{0},dropped{0};
// Present normally executes on the application thread, not on the graphics
// worker carrying current/active. Keep its timing independent of that TLS.
// Frame numbers and absolute timestamps permit correlation with AppDispatch.
struct PresentFrame {u64 start=0,nativeStart=0,end=0,ms=0;u32 frame=0,tid=0;};
static SRWLOCK presentLock=SRWLOCK_INIT;
static PresentFrame presentRows[64];static unsigned presentHead=0,presentTail=0;
static std::atomic<u64> presents{0},presentDropped{0};
static void finishPresent(const PresentFrame &r){
    if(r.nativeStart<r.start||r.end<r.nativeStart)return;
    ++presents;if(r.end-r.start<20000)return;
    if(!TryAcquireSRWLockExclusive(&presentLock)){++presentDropped;return;}
    if(presentHead-presentTail<64)presentRows[presentHead++%64]=r;else ++presentDropped;
    ReleaseSRWLockExclusive(&presentLock);
}
static void add(Stage stage,u64 duration){if(active){current.time[stage]+=duration;++current.calls[stage];}}
static void finish(u64 now){
    if(!active)return;active=false;current.end=now;++frames;
    if(now<current.start||now-current.start<20000)return;
    // Never wait for a logger, allocate or touch disk on the graphics worker.
    if(!TryAcquireSRWLockExclusive(&rowsLock)){++dropped;return;}
    if(head-tail<64)rows[head++%64]=current;else ++dropped;
    ReleaseSRWLockExclusive(&rowsLock);
}
using Marker=void (*)(void*,unsigned,unsigned);
using Post=void (*)(void*);
static Marker originalMarker=nullptr;static Post originalPost=nullptr;
static void marker(void *self,unsigned kind,unsigned frame){
    const uintptr_t caller=(uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base;
    const bool begin=kind==2&&caller==GV_RVA(0x50a02d);
    const bool end=kind==3&&caller==GV_RVA(0x50a101);
    if(begin){current={};current.start=afwt::us();current.ms=GetTickCount64();current.frame=frame;current.tid=GetCurrentThreadId();active=true;}
    const u64 start=(begin||end)?afwt::us():0;
    originalMarker(self,kind,frame);
    if(begin||end)add(begin?BeginMarker:EndMarker,afwt::us()-start);
}
static void post(void *self){
    const bool own=active&&(uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base==GV_RVA(0x50a112);
    const u64 start=own?afwt::us():0;originalPost(self);
    if(own){const u64 now=afwt::us();add(Ffx,now-start);finish(now);}
}
using Submit=void (STDMETHODCALLTYPE*)(ID3D12CommandQueue*,UINT,ID3D12CommandList *const*);
using Fence=HRESULT (STDMETHODCALLTYPE*)(ID3D12CommandQueue*,ID3D12Fence*,UINT64);
static Submit originalSubmit=nullptr;static Fence originalSignal=nullptr,originalWait=nullptr;
static void STDMETHODCALLTYPE submit(ID3D12CommandQueue *q,UINT count,ID3D12CommandList *const*lists){
    const bool own=active&&(uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base==GV_RVA(0x50a06b);
    const u64 start=own?afwt::us():0;originalSubmit(q,count,lists);if(own)add(Execute,afwt::us()-start);
}
static HRESULT STDMETHODCALLTYPE signal(ID3D12CommandQueue *q,ID3D12Fence *f,UINT64 value){
    const bool own=active&&(uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base==GV_RVA(0x50a080);
    const u64 start=own?afwt::us():0;const HRESULT result=originalSignal(q,f,value);if(own)add(Signal,afwt::us()-start);return result;
}
static HRESULT STDMETHODCALLTYPE wait(ID3D12CommandQueue *q,ID3D12Fence *f,UINT64 value){
    const bool own=active&&(uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base==GV_RVA(0x50a095);
    const u64 start=own?afwt::us():0;const HRESULT result=originalWait(q,f,value);if(own)add(Wait,afwt::us()-start);return result;
}
// Worker record 3 hands an 80-byte frame packet to NxAppImpl::slot78. Its
// synchronous command3 waits for the application/Present thread. CPU sampling
// observed that wait at 42782E under worker caller50A0DD. Preserve its bool
// result as well as its exact packet; never move or remove the native wait.
using Dispatch=bool (*)(void*,const void*);
static Dispatch originalDispatch=nullptr;
static bool dispatchAt(uintptr_t caller,void *self,const void *packet){
    const bool own=active&&caller==GV_RVA(0x50a0dd);
    const u64 start=own?afwt::us():0;
    const bool result=originalDispatch(self,packet);
    if(own)add(AppDispatch,afwt::us()-start);
    return result;
}
static bool dispatch(void *self,const void *packet){
    return dispatchAt((uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base,self,packet);
}
static void queueHooks(void **targets,void **hooks,void ***originals){
    bool queued=false;
    for(int i=0;i<3;++i){
        auto st=MH_CreateHook(targets[i],hooks[i],originals[i]);
        if(st==MH_OK){st=MH_QueueEnableHook(targets[i]);queued|=st==MH_OK;}
        logf("WORKER PROBE: queue stage%d prepared %s",i,MH_StatusToString(st));
    }
    // Each immediate enable suspends every game thread. Queue all methods and
    // apply once; otherwise our own startup probe adds three pauses to its trace.
    if(queued)logf("WORKER PROBE: queue hooks apply %s",MH_StatusToString(MH_ApplyQueued()));
}
static bool installed=false,queueAttempted=false;
static void install(){
    static const Sig a{"worker Reflex markers",GV_RVA(0x470080),"40 55 53 56 57 41 56 48 8D 6C 24 C9 48 81 EC 00 01 00 00"};
    static const Sig b{"worker FFX post-submit",GV_RVA(0x478c60),"48 89 4C 24 08 57 48 83 EC 40 48 8B 44 24 50 0F B6 80 70 01 00 00"};
    static const Sig c{"native worker submit dispatch",GV_RVA(0x50a05e),"48 8B 01 4C 8B 43 08 8B 53 10 FF 50 50"};
    if(!checkSig(a)||!checkSig(b)||!checkSig(c)){logf("WORKER PROBE: signatures refused");return;}
    const auto am=MH_CreateHook(g_base+a.rva,(void*)marker,(void**)&originalMarker);
    const auto bm=MH_CreateHook(g_base+b.rva,(void*)post,(void**)&originalPost);
    installed=am==MH_OK&&bm==MH_OK;
    logf("WORKER PROBE: observer timing hooks marker=%s post=%s",MH_StatusToString(am),MH_StatusToString(bm));
    static const Sig d{"worker application frame dispatch",GV_RVA(0x426120),"0F 10 02 0F 10 4A 10 0F 11 81 D8 09 00 00 0F 10 42 20"};
    static const Sig e{"worker application dispatch caller",GV_RVA(0x50a0d4),"0F 29 44 24 60 41 FF 51 78 48 83 EB 80"};
    if(installed&&checkSig(d)&&checkSig(e)){
        const auto dm=MH_CreateHook(g_base+d.rva,(void*)dispatch,(void**)&originalDispatch);
        logf("WORKER PROBE: application dispatch hook %s",MH_StatusToString(dm));
    }else logf("WORKER PROBE: application dispatch UNMEASURED (signature or worker hooks unavailable)");
}
static void poll(){
    if(!installed)return;
    // Native queues are created after the launcher. Resolve all three once;
    // unequal implementations are refused rather than hooked with the wrong original.
    if(!queueAttempted){
        void **v[3]{};bool ready=true;
        for(int i=0;i<3;++i){void *q=nullptr;
            if(!gv_safe_copy(&q,g_base+GV_RVA(0x1ce01f0)+i*8,8)||!q||!gv_safe_copy(&v[i],q,8)||!readable(v[i],0x80)){ready=false;break;}}
        if(ready){queueAttempted=true;
            if(v[0][10]!=v[1][10]||v[0][10]!=v[2][10]||v[0][14]!=v[1][14]||v[0][14]!=v[2][14]||v[0][15]!=v[1][15]||v[0][15]!=v[2][15]){
                logf("WORKER PROBE: unequal queue methods; queue timing refused");
            }else{
                void *targets[]={v[0][10],v[0][14],v[0][15]};void *hooks[]={(void*)submit,(void*)signal,(void*)wait};
                void **originals[]={(void**)&originalSubmit,(void**)&originalSignal,(void**)&originalWait};
                queueHooks(targets,hooks,originals);
            }
        }
    }
    Frame batch[64];unsigned n=0;AcquireSRWLockExclusive(&rowsLock);
    while(tail<head&&n<64)batch[n++]=rows[tail++%64];ReleaseSRWLockExclusive(&rowsLock);
    for(unsigned i=0;i<n;++i){const auto &r=batch[i];u64 sum=0;for(u64 t:r.time)sum+=t;const u64 total=r.end-r.start;
        logf("WORKER SLOW ms=%llu frame=%u tid=%u total=%.3f marker=%.3f/%.3f execute=%.3f(%u) signal=%.3f(%u) wait=%.3f(%u) appDispatch=%.3f(%u) workerPresent=%.3f ffx=%.3f other=%.3f frames=%llu dropped=%llu",
            (unsigned long long)r.ms,r.frame,r.tid,total/1000.,r.time[BeginMarker]/1000.,r.time[EndMarker]/1000.,
            r.time[Execute]/1000.,r.calls[Execute],r.time[Signal]/1000.,r.calls[Signal],r.time[Wait]/1000.,r.calls[Wait],
            r.time[AppDispatch]/1000.,r.calls[AppDispatch],r.time[Present]/1000.,r.time[Ffx]/1000.,(total>=sum?total-sum:0)/1000.,
            (unsigned long long)frames.load(),(unsigned long long)dropped.load());}
    PresentFrame presentBatch[64];n=0;AcquireSRWLockExclusive(&presentLock);
    while(presentTail<presentHead&&n<64)presentBatch[n++]=presentRows[presentTail++%64];
    ReleaseSRWLockExclusive(&presentLock);
    for(unsigned i=0;i<n;++i){const auto &r=presentBatch[i];
        logf("APP PRESENT SLOW ms=%llu frame=%u tid=%u total=%.3f modBefore=%.3f native=%.3f startUs=%llu endUs=%llu frames=%llu dropped=%llu",
            (unsigned long long)r.ms,r.frame,r.tid,(r.end-r.start)/1000.,
            (r.nativeStart-r.start)/1000.,(r.end-r.nativeStart)/1000.,
            (unsigned long long)r.start,(unsigned long long)r.end,
            (unsigned long long)presents.load(),(unsigned long long)presentDropped.load());}
}
}
