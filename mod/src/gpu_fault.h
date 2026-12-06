#pragma once
#include <windows.h>
#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <shlobj.h>
#include <dxgi1_4.h>
#include <MinHook.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "gpu_first_fault.h"

// Bounded, automatic follow-up for a repeated access-denied GPU failure. No
// steady-state tracing on ordinary launches; no INI or Windows setting changes.
namespace gpu_fault {
using Log=void(*)(const char*,...);
static Log report=nullptr;
static bool armed=false,fullSubmissions=false;
static std::atomic<bool> earlyTrace{false};
struct EarlySubmission{unsigned long long id=0;DWORD thread=0;UINT count=0;void *queue=nullptr,*list=nullptr,*caller=nullptr;};
static SRWLOCK earlyLock=SRWLOCK_INIT;
static EarlySubmission early[48]{};
static unsigned long long earlySerial=0;
static std::atomic<bool> dumped{false},candidateDumped{false};
static bool previousFailed(const char* text){
    return text && (std::strstr(text,"D3D12 DEVICE REMOVED: reason 0x887a002b") ||
                    std::strstr(text,"GPU FAULT: reason=0x887a002b") ||
                    (std::strstr(text,"GPU FAULT CANDIDATE: reason=0x887a002b") &&
                     std::strstr(text,"GPU BOOT: only observed device removed")));
}
static HRESULT enableDeviceFaultData(HMODULE module){
    using Get=HRESULT(WINAPI*)(REFIID,void**);
    auto get=module?reinterpret_cast<Get>(GetProcAddress(module,"D3D12GetDebugInterface")):nullptr;
    // A mod cannot guarantee it runs before every D3D12 device in the process.
    // Process-wide debug-layer activation here could remove an existing device.
    ID3D12DeviceRemovedExtendedDataSettings* settings=nullptr;
    const HRESULT hr=get?get(IID_PPV_ARGS(&settings)):E_NOINTERFACE;
    if(SUCCEEDED(hr)&&settings){
        settings->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        settings->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        settings->Release();
    }
    return hr;
}
// Recovery after a second pre-Present loss must keep the game in charge of its
// factories and queues. Configure breadcrumbs on its next device without
// attaching submission probes or loading another D3D12 runtime.
static void recordRepeatedNativeLoss(Log log){
    const auto hr=enableDeviceFaultData(GetModuleHandleW(L"d3d12.dll"));
    if(log)log("GPU FAULT CAPTURE: repeated native startup loss; pre-device DRED 0x%08lx; native queue untouched",(unsigned long)hr);
}
static bool configure(bool enable,Log log){
    report=log;armed=enable;earlyTrace=enable;if(!enable)return false;
    const auto hr=enableDeviceFaultData(LoadLibraryW(L"d3d12.dll"));
    if(report)report("GPU FAULT CAPTURE: previous graphics device loss; DRED setup 0x%08lx; bounded submission trace armed for this launch",(unsigned long)hr);
    return SUCCEEDED(hr);
}
static void fromPrevious(const wchar_t* path,Log log,bool startupLoss=false,bool firstStartup=false){
    char tail[131073]{};FILE* f=_wfopen(path,L"rb");
    if(f){if(!fseek(f,0,SEEK_END)){const long n=ftell(f);fseek(f,n>131072?n-131072:0,SEEK_SET);fread(tail,1,sizeof(tail)-1,f);}fclose(f);}
    fullSubmissions=previousFailed(tail);
    configure(startupLoss||firstStartup||fullSubmissions,log);
}
static SRWLOCK guard=SRWLOCK_INIT;
static IDXGISwapChain3* chain=nullptr; // borrowed; cleared before resize/destruction
static ID3D12Resource* buffers[16]{};
static ID3D12CommandQueue* queues[16]{}; // references owned by the buffer metadata
static UINT bufferCount=0;
static ID3D12GraphicsCommandList* publisher=nullptr;
struct List {ID3D12GraphicsCommandList* ptr=nullptr;unsigned mask=0;void* origin=nullptr;};
static List lists[1024]{};
struct Submit {unsigned long long serial=0;DWORD thread=0;void* queue=nullptr;void* list=nullptr;unsigned writes=0;UINT current=0;void* origin=nullptr;bool own=false;bool wrongQueue=false;};
static Submit recent[32]{};
static unsigned long long serial=0;
static unsigned violations=0;
static List* find(ID3D12GraphicsCommandList* p,bool create){
    const size_t first=(reinterpret_cast<size_t>(p)>>6)%1024;
    for(size_t j=0;j<1024;++j){auto& s=lists[(first+j)%1024];
        if(s.ptr==p)return &s;if(!s.ptr){if(create)s.ptr=p;return create?&s:nullptr;}}
    return nullptr;
}
static void clear(){
    if(!armed)return;AcquireSRWLockExclusive(&guard);chain=nullptr;bufferCount=0;
    for(auto& b:buffers)b=nullptr;for(auto& q:queues)q=nullptr;
    for(auto& l:lists)l.mask=0;ReleaseSRWLockExclusive(&guard);
}
static void bind(IDXGISwapChain3* sc,ID3D12GraphicsCommandList* own){
    if(!armed||!sc)return;AcquireSRWLockExclusive(&guard);
    chain=sc;publisher=own;DXGI_SWAP_CHAIN_DESC1 d{};
    bufferCount=SUCCEEDED(sc->GetDesc1(&d))&&d.BufferCount<=16?d.BufferCount:0;
    for(UINT i=0;i<bufferCount;++i){ID3D12Resource* b=nullptr;
        if(SUCCEEDED(sc->GetBuffer(i,IID_PPV_ARGS(&b)))){buffers[i]=b;
            auto* q=swapchain_queue::get(b);queues[i]=q;if(q)q->Release();b->Release();}}
    if(report)report("GPU FAULT CAPTURE: desktop buffers=%u usage=0x%x swapEffect=%u flags=0x%x",bufferCount,d.BufferUsage,(unsigned)d.SwapEffect,d.Flags);
    ReleaseSRWLockExclusive(&guard);
}
static void address(void* p,char* out,size_t size){
    HMODULE m=nullptr;char name[MAX_PATH]{};
    if(p&&GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCSTR)p,&m)){
        GetModuleFileNameA(m,name,MAX_PATH);const char* last=std::strrchr(name,'\\');
        std::snprintf(out,size,"%s+0x%llx",last?last+1:name,(unsigned long long)((uintptr_t)p-(uintptr_t)m));
    }else std::snprintf(out,size,"%p",p);
}
static void describe(const Submit& s,const char* prefix){
    if(!report)return;char from[160];address(s.origin,from,sizeof(from));
    report("%s serial=%llu thread=%lu queue=%p list=%p owner=%s writes=0x%x current=%u wrongQueue=%d recordedAt=%s",
        prefix,s.serial,s.thread,s.queue,s.list,s.own?"GoTVR publisher":"native/other",s.writes,s.current,s.wrongQueue,from);
}
using Barrier=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,UINT,const D3D12_RESOURCE_BARRIER*);
using Reset=HRESULT(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,ID3D12CommandAllocator*,ID3D12PipelineState*);
using Execute=void(STDMETHODCALLTYPE*)(ID3D12CommandQueue*,UINT,ID3D12CommandList* const*);
static Barrier originalBarrier=nullptr;
static Reset originalReset=nullptr;
static Execute originalExecute=nullptr;
static void STDMETHODCALLTYPE barrier(ID3D12GraphicsCommandList* cl,UINT n,const D3D12_RESOURCE_BARRIER* bs){
    if(armed&&n&&bs){unsigned mask=0;AcquireSRWLockExclusive(&guard);
        for(UINT k=0;k<n;++k)if(bs[k].Type==D3D12_RESOURCE_BARRIER_TYPE_TRANSITION &&
            (bs[k].Transition.StateAfter&(D3D12_RESOURCE_STATE_RENDER_TARGET|D3D12_RESOURCE_STATE_COPY_DEST|D3D12_RESOURCE_STATE_UNORDERED_ACCESS))){
            for(UINT i=0;i<bufferCount;++i)if(bs[k].Transition.pResource==buffers[i])mask|=1u<<i;}
        if(mask)if(auto* s=find(cl,true)){s->mask|=mask;s->origin=__builtin_return_address(0);}
        ReleaseSRWLockExclusive(&guard);}
    originalBarrier(cl,n,bs);
}
static HRESULT STDMETHODCALLTYPE reset(ID3D12GraphicsCommandList* cl,ID3D12CommandAllocator* a,ID3D12PipelineState* p){
    const HRESULT hr=originalReset(cl,a,p);
    if(armed&&SUCCEEDED(hr)){AcquireSRWLockExclusive(&guard);if(auto* s=find(cl,false)){s->mask=0;s->origin=nullptr;}ReleaseSRWLockExclusive(&guard);}
    return hr;
}
static void STDMETHODCALLTYPE execute(ID3D12CommandQueue* q,UINT n,ID3D12CommandList* const* ls){
    if(earlyTrace.load(std::memory_order_relaxed)&&n&&ls){
        AcquireSRWLockExclusive(&earlyLock);
        const auto id=++earlySerial;early[id%48]={id,GetCurrentThreadId(),n,q,ls[0],__builtin_return_address(0)};
        ReleaseSRWLockExclusive(&earlyLock);
    }
    if(fullSubmissions&&n&&ls){AcquireSRWLockExclusive(&guard);
        if(chain){const UINT idx=chain->GetCurrentBackBufferIndex();
            for(UINT i=0;i<n;++i){auto* cl=static_cast<ID3D12GraphicsCommandList*>(ls[i]);
                const auto* l=find(cl,false);if(!l||!l->mask)continue;
                Submit s{++serial,GetCurrentThreadId(),q,cl,l->mask,idx,l->origin,cl==publisher,false};
                for(UINT b=0;b<bufferCount;++b)if((s.writes&(1u<<b))&&queues[b]&&queues[b]!=q)s.wrongQueue=true;
                recent[s.serial%32]=s;
                if((idx>=bufferCount || (s.writes&~(1u<<idx)) || s.wrongQueue)&&violations++<16)
                    describe(s,"GPU SUBMIT VIOLATION");
            }}ReleaseSRWLockExclusive(&guard);}
    // Observe; never skip or alter a game command list to hide the crash.
    originalExecute(q,n,ls);
}
static SRWLOCK installLock=SRWLOCK_INIT;
static bool earlyHook=false;
static void installEarly(ID3D12CommandQueue* q){
    if(!earlyTrace.load()||!q)return;
    AcquireSRWLockExclusive(&installLock);
    if(!earlyHook){
        auto* target=(*reinterpret_cast<void***>(q))[10];
        auto status=MH_CreateHook(target,(void*)execute,(void**)&originalExecute);
        if(status==MH_OK)status=MH_EnableHook(target);
        earlyHook=status==MH_OK;
        if(report)report("GPU BOOT TRACE: pre-Present ExecuteCommandLists recorder %s",MH_StatusToString(status));
    }
    ReleaseSRWLockExclusive(&installLock);
}
static void install(ID3D12CommandQueue* q,ID3D12GraphicsCommandList* cl){
    if(!fullSubmissions||!q||!cl)return;static bool attempted=false;if(attempted)return;attempted=true;
    void** qv=*reinterpret_cast<void***>(q);void** cv=*reinterpret_cast<void***>(cl);
    struct Hook{void* target;void* fn;void** old;const char* name;};
    Hook hooks[]={{qv[10],(void*)execute,(void**)&originalExecute,"ExecuteCommandLists"},
        {cv[26],(void*)barrier,(void**)&originalBarrier,"ResourceBarrier"},
        {cv[10],(void*)reset,(void**)&originalReset,"Reset"}};
    bool all=true;unsigned queued=0;
    for(auto& h:hooks){if(h.fn==(void*)execute&&earlyHook)continue;auto hr=MH_CreateHook(h.target,h.fn,h.old);
        if(hr==MH_OK){hr=MH_QueueEnableHook(h.target);if(hr==MH_OK)++queued;}
        if(report)report("GPU FAULT CAPTURE: %s hook %s",h.name,MH_StatusToString(hr));all=all&&hr==MH_OK;}
    if(queued){auto hr=MH_ApplyQueued();if(report)report("GPU FAULT CAPTURE: submission hooks %s / apply %s",all?"complete":"partial",MH_StatusToString(hr));}
}
static void capture(ID3D12Device* dev,HRESULT reason,const char* where,bool provisional=false){
    if(!provisional&&dev&&FAILED(reason))gpu_first_fault::observed(dev,reason,where);
    if(!dev||!FAILED(reason)||!report)return;
    auto& reported=provisional?candidateDumped:dumped;
    if(reported.exchange(true))return;
    report("%s: reason=0x%08lx at=%s diagnostic=%d",provisional?"GPU FAULT CANDIDATE":"GPU FAULT",(unsigned long)reason,where,armed);
    if(armed){
        EarlySubmission copy[48]{};unsigned long long last;
        AcquireSRWLockShared(&earlyLock);last=earlySerial;std::memcpy(copy,early,sizeof copy);ReleaseSRWLockShared(&earlyLock);
        report("GPU BOOT TRACE: captured submissions=%llu",last);
        for(auto i=last>47?last-47:1;i<=last;++i){
            const auto& row=copy[i%48];if(row.id!=i)continue;MEMORY_BASIC_INFORMATION m{};
            char file[MAX_PATH]={};if(VirtualQuery(row.caller,&m,sizeof m))GetModuleFileNameA((HMODULE)m.AllocationBase,file,MAX_PATH);
            const char* name=std::strrchr(file,92);name=name?name+1:file;
            report("GPU BOOT SUBMIT: %llu thread=%lu queue=%p firstList=%p count=%u from=%s+0x%llx",
              i,row.thread,row.queue,row.list,row.count,name,(unsigned long long)((uintptr_t)row.caller-(uintptr_t)m.AllocationBase));
        }
    }
    if(armed&&TryAcquireSRWLockShared(&guard)){
        const auto first=serial>31?serial-31:1;
        for(auto i=first;i<=serial;++i)if(recent[i%32].serial==i)describe(recent[i%32],"GPU SUBMIT RECENT");
        ReleaseSRWLockShared(&guard);
    }
    if(!provisional){
        report("GPU DRED: original game device scheduled for fault-only analysis in gpu-first-fault.log");
        return;
    }
    ID3D12InfoQueue* info=nullptr;
    if(SUCCEEDED(dev->QueryInterface(IID_PPV_ARGS(&info)))&&info){
        const UINT64 n=info->GetNumStoredMessagesAllowedByRetrievalFilter();
        unsigned printed=0;
        for(UINT64 i=n;i>0&&n-i<256&&printed<24;--i){
            SIZE_T size=0;if(FAILED(info->GetMessage(i-1,nullptr,&size))||size>16384||size<sizeof(D3D12_MESSAGE))continue;
            alignas(D3D12_MESSAGE) unsigned char bytes[16384];auto* m=reinterpret_cast<D3D12_MESSAGE*>(bytes);
            if(SUCCEEDED(info->GetMessage(i-1,m,&size))&&m->Severity<=D3D12_MESSAGE_SEVERITY_WARNING){
                report("GPU VALIDATION: id=%u severity=%u %.650s",unsigned(m->ID),unsigned(m->Severity),m->pDescription?m->pDescription:"");++printed;
            }
        }
        report("GPU VALIDATION: stored=%llu reported=%u",n,printed);info->Release();
    }
#if defined(__ID3D12DeviceRemovedExtendedData1_INTERFACE_DEFINED__)
    ID3D12DeviceRemovedExtendedData1* dred=nullptr;
    const HRESULT qi=dev->QueryInterface(IID_PPV_ARGS(&dred));
    if(FAILED(qi)||!dred){report("GPU DRED: unavailable 0x%08lx",(unsigned long)qi);return;}
    D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT1 out{};
    const HRESULT hr=dred->GetAutoBreadcrumbsOutput1(&out);
    report("GPU DRED: breadcrumbs result=0x%08lx",(unsigned long)hr);
    unsigned nodes=0;
    for(auto* p=out.pHeadAutoBreadcrumbNode;SUCCEEDED(hr)&&p&&nodes<64;p=p->pNext,++nodes){
        const UINT done=p->pLastBreadcrumbValue?*p->pLastBreadcrumbValue:0;
        report("GPU DRED: list=%p queue=%p completed=%u/%u name=%.120s",p->pCommandList,p->pCommandQueue,done,p->BreadcrumbCount,p->pCommandListDebugNameA?p->pCommandListDebugNameA:"(unnamed)");
        if(p->pCommandHistory&&p->pLastBreadcrumbValue&&done<=p->BreadcrumbCount){
            const UINT oldest=p->BreadcrumbCount>65536?p->BreadcrumbCount-65536:0;
            const UINT start=done>4?done-4:0;
            for(UINT64 i=start>oldest?start:oldest;i<p->BreadcrumbCount&&i<UINT64(done)+4;++i)
                report("GPU DRED OP: index=%llu op=%u next=%d",i,(unsigned)p->pCommandHistory[i%65536],i==done);}
    }
    D3D12_DRED_PAGE_FAULT_OUTPUT1 fault{};
    const HRESULT fh=dred->GetPageFaultAllocationOutput1(&fault);
    report("GPU DRED: nodes=%u pageFaultResult=0x%08lx VA=0x%llx",nodes,(unsigned long)fh,(unsigned long long)fault.PageFaultVA);
    for(int kind=0;SUCCEEDED(fh)&&kind<2;++kind){unsigned count=0;
        for(auto* p=kind?fault.pHeadRecentFreedAllocationNode:fault.pHeadExistingAllocationNode;p&&count<16;p=p->pNext,++count)
            report("GPU DRED ALLOCATION: freed=%d type=%u object=%p name=%.120s",kind,(unsigned)p->AllocationType,p->pObject,p->ObjectNameA?p->ObjectNameA:"(unnamed)");}
    dred->Release();
#else
    // Older MinGW SDKs expose the DRED settings but not the output interfaces.
    // Keep the bounded submission trace (the useful evidence in the tester's
    // report) and the actual queue repair independent of optional SDK metadata.
    report("GPU DRED: extended output unavailable in this build SDK; submission trace retained");
#endif
}
// The game can lose its device before GoTVR has even received a back buffer.
// Keep one owned device reference through startup on a recovery launch.
static SRWLOCK startupLock=SRWLOCK_INIT;
static ID3D12Device* startupDevice=nullptr;
static IUnknown* startupIdentity=nullptr;
static std::atomic<bool> startupEnded{false};
static UINT64 presentGeneration=0;
static bool startupConfirmed=false, severalCandidates=false, singleCandidateLost=false;

// Takes two owned references, then releases anything displaced outside the lock.
static void observeDevice(ID3D12Device* device,bool game,UINT64 generation){
    if(!device)return;
    IUnknown* identity=nullptr;
    if(FAILED(device->QueryInterface(IID_PPV_ARGS(&identity)))||!identity){device->Release();return;}
    ID3D12Device* retired=nullptr;IUnknown* retiredId=nullptr;
    AcquireSRWLockExclusive(&startupLock);
    if(!startupEnded.load(std::memory_order_relaxed)&&(!game||generation>=presentGeneration)){
        const bool select=game||(!startupConfirmed&&!severalCandidates&&!startupDevice);
        if(select){
            if(startupIdentity!=identity){
                retired=startupDevice;startupDevice=device;device=nullptr;
                retiredId=startupIdentity;startupIdentity=identity;identity=nullptr;
                singleCandidateLost=false;
            }
            if(game){presentGeneration=generation;startupConfirmed=true;singleCandidateLost=false;}
        }else if(!startupConfirmed&&startupIdentity!=identity){
            severalCandidates=true;singleCandidateLost=false;
        }
    }
    ReleaseSRWLockExclusive(&startupLock);
    if(retired)retired->Release();if(retiredId)retiredId->Release();
    if(device)device->Release();if(identity)identity->Release();
}
static void trackQueue(IUnknown* unknown,bool game,UINT64 generation){
    if(!unknown||startupEnded.load(std::memory_order_acquire))return;
    ID3D12CommandQueue* q=nullptr;
    if(FAILED(unknown->QueryInterface(IID_PPV_ARGS(&q)))||!q)return;
    ID3D12Device* device=nullptr;
    if(SUCCEEDED(q->GetDevice(IID_PPV_ARGS(&device)))&&device){
        installEarly(q);observeDevice(device,game,generation);
    }
    q->Release();
}
static void trackStartup(IUnknown* unknown,bool game){trackQueue(unknown,game,0);}
static bool singleStartupLoss(){
    AcquireSRWLockShared(&startupLock);const bool lost=singleCandidateLost;ReleaseSRWLockShared(&startupLock);return lost;
}
static void pollStartup(bool firstImage){
    if(startupEnded.load(std::memory_order_acquire))return;
    IUnknown* retired=nullptr;
    AcquireSRWLockExclusive(&startupLock);
    auto* device=startupDevice;
    if(firstImage){
        startupDevice=nullptr;retired=startupIdentity;startupIdentity=nullptr;
        startupEnded.store(true,std::memory_order_release);earlyTrace=false;singleCandidateLost=false;
    }else if(device)device->AddRef();
    const bool previouslyConfirmed=startupConfirmed;
    ReleaseSRWLockExclusive(&startupLock);
    if(retired)retired->Release();
    if(!device)return;
    const HRESULT reason=device->GetDeviceRemovedReason();
    if(FAILED(reason)){
        AcquireSRWLockExclusive(&startupLock);
        const bool current=!startupEnded.load(std::memory_order_relaxed)&&startupDevice==device;
        const bool confirmed=firstImage?previouslyConfirmed:(current&&startupConfirmed);
        // Preserve existing early recovery when exactly one device is visible. If
        // another device was seen, only the engine's actual device can end recovery.
        if(current&&!startupConfirmed&&!severalCandidates)singleCandidateLost=true;
        ReleaseSRWLockExclusive(&startupLock);
        capture(device,reason,confirmed?"game device before first headset frame":"unconfirmed factory device before first native Present",!confirmed);
    }
    device->Release();
}
// Capture evidence before a publisher exists. Read Nixxes' previous log
// before signalling the early loader to enter the game, including redirected Documents.
static bool priorNativeLoss(){
    wchar_t dir[MAX_PATH];
    using Folder=HRESULT(WINAPI*)(HWND,int,HANDLE,DWORD,LPWSTR);
    HMODULE shell=LoadLibraryW(L"shell32.dll");if(!shell)return false;
    auto folder=reinterpret_cast<Folder>(GetProcAddress(shell,"SHGetFolderPathW"));
    const auto hr=folder?folder(nullptr,CSIDL_PERSONAL|CSIDL_FLAG_DONT_VERIFY,nullptr,SHGFP_TYPE_CURRENT,dir):E_NOINTERFACE;
    FreeLibrary(shell);if(FAILED(hr))return false;
    wchar_t path[2*MAX_PATH];swprintf(path,2*MAX_PATH,L"%ls\\Ghost of Tsushima DIRECTOR'S CUT\\Ghost of Tsushima DIRECTOR'S CUT.log",dir);
    FILE* f=_wfopen(path,L"rb");if(!f)return false;
    if(fseek(f,0,SEEK_END)){fclose(f);return false;}const long n=ftell(f);
    if(n<=0){fclose(f);return false;}
    constexpr long limit=512*1024;const long count=n<limit?n:limit;
    if(fseek(f,n-count,SEEK_SET)){fclose(f);return false;}
    std::string text(static_cast<size_t>(count),'\0');
    const size_t used=fread(text.data(),1,text.size(),f);fclose(f);text.resize(used);
    const auto pos=text.rfind("[Startup] Build:");
    return render_size_startup::nativePipelineLoss(text.c_str()+(pos==std::string::npos?0:pos));
}

namespace native_boot {
static std::atomic<bool> bypass{false},closed{false};
static SRWLOCK lock=SRWLOCK_INIT;
static std::atomic<bool> nativePresented{false},queueRecovery{false};
// A marker on this swapchain avoids holding it across native recreates. It also
// distinguishes a freshly allocated swapchain at an address the game reused.
static const GUID recoveryKey={0x1c186429,0xa935,0x4c9e,{0x92,0x40,0xd0,0x99,0x6e,0x52,0x43,0x0f}};
static bool presented(){return nativePresented.load(std::memory_order_acquire);}
static void enableQueueRecovery(){queueRecovery.store(true,std::memory_order_release);}
static bool queuesEnabled(){return queueRecovery.load(std::memory_order_acquire);}
static void afterPresent(IDXGISwapChain* chain,bool advanced){
    if(chain&&advanced&&!closed.load(std::memory_order_acquire))nativePresented.store(true,std::memory_order_release);
}
static bool attempted(IDXGISwapChain* chain){
    UINT value=0,bytes=sizeof(value);
    return chain&&SUCCEEDED(chain->GetPrivateData(recoveryKey,&bytes,&value))&&bytes==sizeof(value)&&value==1;
}
static ID3D12Fence* first=nullptr;
static ID3D12CommandQueue* owner=nullptr;
static IUnknown* ownerIdentity=nullptr;
static UINT64 generation=0;
static bool creating=false;

static UINT64 begin(IDXGISwapChain* sc,ID3D12CommandQueue* verified=nullptr){
    if(!sc||closed.load(std::memory_order_acquire))return 0;
    ID3D12CommandQueue* q=verified;UINT bytes=sizeof(q);
    if(q)q->AddRef();
    else if(FAILED(sc->GetPrivateData(swapchain_queue::queueKey,&bytes,&q))||!q)return 0;
    IUnknown* identity=nullptr;
    if(FAILED(q->QueryInterface(IID_PPV_ARGS(&identity)))||!identity){q->Release();return 0;}
    ID3D12CommandQueue* oldQ=nullptr;IUnknown* oldId=nullptr;ID3D12Fence* oldFence=nullptr;
    UINT64 current=0;bool changed=false;
    // Keep a reference for the ownership callback even if release races this call.
    ID3D12CommandQueue* presentQueue=q;presentQueue->AddRef();
    AcquireSRWLockExclusive(&lock);
    if(!closed.load(std::memory_order_relaxed)){
        if(identity!=ownerIdentity){
            oldQ=owner;owner=q;q=nullptr;oldId=ownerIdentity;ownerIdentity=identity;identity=nullptr;
            oldFence=first;first=nullptr;creating=false;++generation;changed=true;
        }
        current=generation;
    }
    ReleaseSRWLockExclusive(&lock);
    if(oldQ)oldQ->Release();if(oldId)oldId->Release();if(oldFence)oldFence->Release();
    if(q)q->Release();if(identity)identity->Release();
    if(changed)trackQueue(presentQueue,true,current);
    presentQueue->Release();
    return current;
}
static void submitted(UINT64 token,bool shown){
    if(!token||!shown)return;
    ID3D12CommandQueue* q=nullptr;
    AcquireSRWLockExclusive(&lock);
    if(!closed.load(std::memory_order_relaxed)&&generation==token&&!first&&!creating&&owner){
        q=owner;q->AddRef();creating=true;
    }
    ReleaseSRWLockExclusive(&lock);
    if(!q)return;
    ID3D12Fence* f=nullptr;ID3D12Device* d=nullptr;
    if(SUCCEEDED(q->GetDevice(IID_PPV_ARGS(&d)))&&d){
        const HRESULT made=d->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&f));
        if(f&&(FAILED(made)||FAILED(q->Signal(f,1)))){f->Release();f=nullptr;}
        d->Release();
    }
    q->Release();
    AcquireSRWLockExclusive(&lock);
    if(!closed.load(std::memory_order_relaxed)&&generation==token){
        first=f;f=nullptr;creating=false;
    }
    ReleaseSRWLockExclusive(&lock);if(f)f->Release();
}
// Called only after verified native output and deferred factory installation,
// before the next native Present rotates its current back buffer.
static UINT64 prepare(IDXGISwapChain* sc,bool* missingOwner=nullptr){
    if(missingOwner)*missingOwner=false;
    if(!queuesEnabled()||!sc||closed.load(std::memory_order_acquire))return 0;
    AcquireSRWLockShared(&lock);const bool pending=first||creating;ReleaseSRWLockShared(&lock);
    if(pending)return 0; // A different buffer may have a different owner while the first fence is in flight.
    IDXGISwapChain3* chain=nullptr;
    if(FAILED(sc->QueryInterface(IID_PPV_ARGS(&chain)))||!chain)return 0;
    ID3D12CommandQueue* q=swapchain_queue::get(chain);
    if(!q&&!attempted(chain)){
        const UINT attemptedRecovery=1;
        if(SUCCEEDED(chain->SetPrivateData(recoveryKey,sizeof(attemptedRecovery),&attemptedRecovery)) &&
           swapchain_queue::recover(chain))q=swapchain_queue::get(chain);
    }
    if(missingOwner)*missingOwner=!q;
    const UINT64 token=q?begin(chain,q):0;
    if(q)q->Release();chain->Release();return token;
}
static bool finished(){
    AcquireSRWLockShared(&lock);const UINT64 n=first?first->GetCompletedValue():0;
    ReleaseSRWLockShared(&lock);return n!=~UINT64(0)&&n>=1;
}
static void release(){
    AcquireSRWLockExclusive(&lock);
    closed.store(true,std::memory_order_release);++generation;creating=false;
    ID3D12Fence* f=first;first=nullptr;ID3D12CommandQueue* q=owner;owner=nullptr;IUnknown* id=ownerIdentity;ownerIdentity=nullptr;
    ReleaseSRWLockExclusive(&lock);
    if(f)f->Release();if(q)q->Release();if(id)id->Release();
}
}
} // namespace gpu_fault
