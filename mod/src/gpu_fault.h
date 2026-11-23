#pragma once
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <MinHook.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

// Bounded, automatic follow-up for a repeated access-denied GPU failure. No
// steady-state tracing on ordinary launches; no INI or Windows setting changes.
namespace gpu_fault {
using Log=void(*)(const char*,...);
static Log report=nullptr;
static bool armed=false;
static std::atomic<bool> dumped{false};
static bool previousFailed(const char* text){
    return text && (std::strstr(text,"D3D12 DEVICE REMOVED: reason 0x887a002b") ||
                    std::strstr(text,"GPU FAULT: reason=0x887a002b"));
}
static bool configure(bool enable,Log log){
    report=log;armed=enable;if(!enable)return false;
    HMODULE module=LoadLibraryW(L"d3d12.dll");
    using Get=HRESULT(WINAPI*)(REFIID,void**);
    auto get=module?reinterpret_cast<Get>(GetProcAddress(module,"D3D12GetDebugInterface")):nullptr;
    ID3D12DeviceRemovedExtendedDataSettings* settings=nullptr;
    const HRESULT hr=get?get(IID_PPV_ARGS(&settings)):E_NOINTERFACE;
    if(SUCCEEDED(hr)&&settings){
        settings->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        settings->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        settings->Release();
    }
    if(report)report("GPU FAULT CAPTURE: previous access-denied crash; DRED setup 0x%08lx; bounded back-buffer submission trace armed for this launch",(unsigned long)hr);
    return SUCCEEDED(hr);
}
static void fromPrevious(const wchar_t* path,Log log){
    char tail[131073]{};FILE* f=_wfopen(path,L"rb");
    if(f){if(!fseek(f,0,SEEK_END)){const long n=ftell(f);fseek(f,n>131072?n-131072:0,SEEK_SET);fread(tail,1,sizeof(tail)-1,f);}fclose(f);}
    configure(previousFailed(tail),log);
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
    if(armed&&n&&ls){AcquireSRWLockExclusive(&guard);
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
static void install(ID3D12CommandQueue* q,ID3D12GraphicsCommandList* cl){
    if(!armed||!q||!cl)return;static bool attempted=false;if(attempted)return;attempted=true;
    void** qv=*reinterpret_cast<void***>(q);void** cv=*reinterpret_cast<void***>(cl);
    struct Hook{void* target;void* fn;void** old;const char* name;};
    Hook hooks[]={{qv[10],(void*)execute,(void**)&originalExecute,"ExecuteCommandLists"},
        {cv[26],(void*)barrier,(void**)&originalBarrier,"ResourceBarrier"},
        {cv[10],(void*)reset,(void**)&originalReset,"Reset"}};
    bool all=true;unsigned queued=0;
    for(auto& h:hooks){auto hr=MH_CreateHook(h.target,h.fn,h.old);
        if(hr==MH_OK){hr=MH_QueueEnableHook(h.target);if(hr==MH_OK)++queued;}
        if(report)report("GPU FAULT CAPTURE: %s hook %s",h.name,MH_StatusToString(hr));all=all&&hr==MH_OK;}
    if(queued){auto hr=MH_ApplyQueued();if(report)report("GPU FAULT CAPTURE: submission hooks %s / apply %s",all?"complete":"partial",MH_StatusToString(hr));}
}
static void capture(ID3D12Device* dev,HRESULT reason,const char* where){
    if(!dev||!FAILED(reason)||dumped.exchange(true)||!report)return;
    report("GPU FAULT: reason=0x%08lx at=%s diagnostic=%d",(unsigned long)reason,where,armed);
    if(armed){AcquireSRWLockExclusive(&guard);
        const auto first=serial>31?serial-31:1;
        for(auto i=first;i<=serial;++i)if(recent[i%32].serial==i)describe(recent[i%32],"GPU SUBMIT RECENT");
        ReleaseSRWLockExclusive(&guard);}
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
        if(p->pCommandHistory){const UINT at=done<p->BreadcrumbCount?done:p->BreadcrumbCount;
            const UINT end=at+4<p->BreadcrumbCount?at+4:p->BreadcrumbCount;
            for(UINT i=at>4?at-4:0;i<end;++i)report("GPU DRED OP: index=%u op=%u next=%d",i,(unsigned)p->pCommandHistory[i],i==done);}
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
} // namespace gpu_fault
