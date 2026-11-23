#pragma once
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <MinHook.h>
#include <cstring>
#include <cstdint>

// A back buffer may be written only on its present queue. GetDevice on a
// swapchain retrieves the device, not the queue passed to CreateSwapChain.
// Attach that queue to the actual buffers; never retain the swapchain itself.
namespace swapchain_queue {
// Keep the injected copy and its Present in the same critical section. Without
// this, another presenter can rotate the buffer while the copy is being built.
// CRITICAL_SECTION is recursive for DXGI's Present -> Present1 call chains.
struct PresentScope {
    CRITICAL_SECTION* lock;
    PresentScope(CRITICAL_SECTION& cs,bool active):lock(active?&cs:nullptr){if(lock)EnterCriticalSection(lock);}
    ~PresentScope(){if(lock)LeaveCriticalSection(lock);}
    PresentScope(const PresentScope&)=delete;
    PresentScope& operator=(const PresentScope&)=delete;
};
static const GUID queueKey = {0x57f52df4,0x75b5,0x47bc,{0xb4,0x16,0x77,0x6f,0x0a,0x6a,0x32,0x19}};
using Log = void (*)(const char*, ...);
static Log report = nullptr;
static void* native(void* p) {
    // NVIDIA's documented proxy-unwrapping IID has normal COM ownership.
    // The caller still owns p, so the returned native pointer may be borrowed.
    static const GUID baseIID={0xadec44e2,0x61f0,0x45c3,{0xad,0x9f,0x1b,0x37,0x37,0x92,0x84,0xff}};
    IUnknown* base=nullptr;
    if(p && SUCCEEDED(static_cast<IUnknown*>(p)->QueryInterface(baseIID,(void**)&base)) && base){base->Release();return base;}
    return p;
}
// Streamline can replace entries in DXGI's OWN factory vtable. Unwrapping the
// factory therefore does not suffice: hooking that entry sees the application's
// queue, before DLSS-G substitutes its internal present queue. Recover the native
// method RVA from the matching module's on-disk vtable, then hook that method.
// This does not load/execute another DXGI image or alter the wrapper's vtable.
// If provenance cannot be checked, refuse the hook rather than certify a queue.
struct NativeFactoryImage {
    HANDLE file=INVALID_HANDLE_VALUE,mapping=nullptr;
    const unsigned char* bytes=nullptr;size_t length=0;
    HMODULE module=nullptr;const IMAGE_NT_HEADERS64* nt=nullptr;
    ~NativeFactoryImage(){if(bytes)UnmapViewOfFile(bytes);if(mapping)CloseHandle(mapping);if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
    const unsigned char* at(size_t offset,size_t count) const {
        return offset<=length && count<=length-offset?bytes+offset:nullptr;
    }
    const unsigned char* rva(DWORD address,size_t count,bool executable=false) const {
        if(!nt)return nullptr;
        const auto* sections=IMAGE_FIRST_SECTION(nt);
        for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& s=sections[i];
            if(address<s.VirtualAddress)continue;const size_t delta=address-s.VirtualAddress;
            if(delta>s.SizeOfRawData || count>s.SizeOfRawData-delta)continue;
            if(executable && !(s.Characteristics&IMAGE_SCN_MEM_EXECUTE))return nullptr;
            return at(size_t(s.PointerToRawData)+delta,count);
        }return nullptr;
    }
    bool open(void** table){
        if(!table || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(table),&module))return false;
        wchar_t path[MAX_PATH]{};if(!GetModuleFileNameW(module,path,MAX_PATH))return false;
        const wchar_t* name=wcsrchr(path,L'\\');if(!name || _wcsicmp(name+1,L"dxgi.dll"))return false;
        file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
        LARGE_INTEGER size{};if(file==INVALID_HANDLE_VALUE || !GetFileSizeEx(file,&size) || size.QuadPart<sizeof(IMAGE_DOS_HEADER) || size.QuadPart>128*1024*1024)return false;
        length=size_t(size.QuadPart);mapping=CreateFileMappingW(file,nullptr,PAGE_READONLY,0,0,nullptr);
        if(!mapping || !(bytes=static_cast<const unsigned char*>(MapViewOfFile(mapping,FILE_MAP_READ,0,0,0))))return false;
        const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(bytes);
        if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0)return false;
        nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(at(size_t(dos->e_lfanew),sizeof(IMAGE_NT_HEADERS64)));
        if(!nt || nt->Signature!=IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
           nt->FileHeader.SizeOfOptionalHeader!=sizeof(IMAGE_OPTIONAL_HEADER64) || nt->FileHeader.NumberOfSections>96)return false;
        if(!at(size_t(dos->e_lfanew)+sizeof(IMAGE_NT_HEADERS64),nt->FileHeader.NumberOfSections*sizeof(IMAGE_SECTION_HEADER)))return false;
        const auto* loadedDos=reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
        if(loadedDos->e_magic!=IMAGE_DOS_SIGNATURE || loadedDos->e_lfanew!=dos->e_lfanew)return false;
        const auto* loaded=reinterpret_cast<const IMAGE_NT_HEADERS64*>(reinterpret_cast<const unsigned char*>(module)+loadedDos->e_lfanew);
        return loaded->Signature==nt->Signature && loaded->FileHeader.TimeDateStamp==nt->FileHeader.TimeDateStamp &&
            loaded->OptionalHeader.SizeOfImage==nt->OptionalHeader.SizeOfImage && loaded->OptionalHeader.CheckSum==nt->OptionalHeader.CheckSum;
    }
    void* method(void** slot) const {
        const auto offset=reinterpret_cast<uintptr_t>(slot)-reinterpret_cast<uintptr_t>(module);
        if(!nt || offset>=nt->OptionalHeader.SizeOfImage)return nullptr;
        const auto* p=rva(DWORD(offset),sizeof(uint64_t));if(!p)return nullptr;
        uint64_t address=0;std::memcpy(&address,p,sizeof(address));
        if(address<nt->OptionalHeader.ImageBase || address-nt->OptionalHeader.ImageBase>=nt->OptionalHeader.SizeOfImage)return nullptr;
        const DWORD code=DWORD(address-nt->OptionalHeader.ImageBase);
        return rva(code,16,true)?reinterpret_cast<unsigned char*>(module)+code:nullptr;
    }
};
static bool sameObject(IUnknown* a, IUnknown* b) {
    if (!a || !b) return a == b;
    IUnknown *ia=nullptr,*ib=nullptr;
    a->QueryInterface(IID_PPV_ARGS(&ia)); b->QueryInterface(IID_PPV_ARGS(&ib));
    const bool same=ia && ib && ia==ib;
    if(ia)ia->Release(); if(ib)ib->Release(); return same;
}
static ID3D12CommandQueue* asQueue(IUnknown* object) {
    auto* p=static_cast<IUnknown*>(native(object)); ID3D12CommandQueue* q=nullptr;
    if(p)p->QueryInterface(IID_PPV_ARGS(&q));
    if(q && q->GetDesc().Type != D3D12_COMMAND_LIST_TYPE_DIRECT){q->Release();q=nullptr;}
    return q;
}
// Moving capture from the game's queue to an interposer's present queue must
// retain both dependencies: game color/guides are ready before capture, and the
// game cannot reuse those resources before capture has finished. GPU waits only.
struct ProducerOrder {
    ID3D12CommandQueue* producer=nullptr;
    ID3D12Fence* ready=nullptr;UINT64 value=0;
    void clear(){if(ready)ready->Release();ready=nullptr;if(producer)producer->Release();producer=nullptr;value=0;}
    bool configure(IUnknown* queue,ID3D12Device* device){
        clear();producer=asQueue(queue);if(!producer)return false;
        ID3D12Device* owner=nullptr;const HRESULT hr=producer->GetDevice(IID_PPV_ARGS(&owner));
        const bool same=SUCCEEDED(hr)&&sameObject(owner,device);if(owner)owner->Release();
        if(!same)clear();return same;
    }
    HRESULT before(ID3D12CommandQueue* target){
        if(!producer||!target)return E_INVALIDARG;
        if(producer==target)return S_OK;
        if(!ready){ID3D12Device* device=nullptr;HRESULT hr=producer->GetDevice(IID_PPV_ARGS(&device));
            if(FAILED(hr))return hr;hr=device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&ready));device->Release();if(FAILED(hr))return hr;}
        const UINT64 next=++value;HRESULT hr=producer->Signal(ready,next);
        return FAILED(hr)?hr:target->Wait(ready,next);
    }
    HRESULT after(ID3D12CommandQueue* target,ID3D12Fence* completed,UINT64 serial){
        if(!producer||!target||!completed)return E_INVALIDARG;
        return producer==target?S_OK:producer->Wait(completed,serial);
    }
};
// GetPrivateData adds a reference to an interface set with SetPrivateDataInterface.
static ID3D12CommandQueue* get(ID3D12Resource* buffer) {
    ID3D12CommandQueue* q=nullptr; UINT size=sizeof(q);
    if(!buffer || FAILED(buffer->GetPrivateData(queueKey,&size,&q)))return nullptr;
    return q;
}
static ID3D12CommandQueue* get(IDXGISwapChain3* chain) {
    ID3D12Resource* buffer=nullptr;
    if(!chain || FAILED(chain->GetBuffer(chain->GetCurrentBackBufferIndex(),IID_PPV_ARGS(&buffer))))return nullptr;
    auto* q=get(buffer);buffer->Release();return q;
}
static bool remember(IDXGISwapChain* chain, IUnknown* creationQueue,
                     IUnknown* const* perBuffer=nullptr) {
    if(!chain)return false;
    auto* sc=static_cast<IDXGISwapChain*>(native(chain));
    DXGI_SWAP_CHAIN_DESC desc{};if(FAILED(sc->GetDesc(&desc)))return false;
    ID3D12CommandQueue* common=asQueue(creationQueue);
    bool uniform=true,ok=true;
    for(UINT i=0;i<desc.BufferCount;++i){
        ID3D12CommandQueue* q=perBuffer?asQueue(perBuffer[i]):common;
        if(perBuffer && !sameObject(common,q))uniform=false;
        ID3D12Resource* buffer=nullptr;
        if(SUCCEEDED(sc->GetBuffer(i,IID_PPV_ARGS(&buffer)))){
            ok=SUCCEEDED(buffer->SetPrivateDataInterface(queueKey,q)) && q && ok;buffer->Release();
        }else ok=false;
        if(perBuffer && q)q->Release();
    }
    // Ordinary ResizeBuffers retains the queue. A heterogeneous ResizeBuffers1
    // must retain its per-buffer assignments, not invent a single common queue.
    ok=SUCCEEDED(sc->SetPrivateDataInterface(queueKey,uniform?common:nullptr)) && ok;
    if(common)common->Release();
    return ok;
}
static bool resized(IDXGISwapChain* chain, IUnknown* const* perBuffer=nullptr) {
    if(perBuffer)return remember(chain,perBuffer[0],perBuffer);
    ID3D12CommandQueue* q=nullptr;UINT size=sizeof(q);
    auto* sc=static_cast<IDXGISwapChain*>(native(chain));
    if(!sc || FAILED(sc->GetPrivateData(queueKey,&size,&q)))return false;
    const bool ok=remember(sc,q);if(q)q->Release();return ok;
}
static void created(HRESULT hr,IDXGISwapChain* chain,IUnknown* q) {
    if(SUCCEEDED(hr) && chain){const bool ok=remember(chain,q);
        if(report)report("PRESENT QUEUE: native DXGI creation %s (swapchain %p queue %p)",ok?"verified":"unavailable",chain,native(q));}
}
using Create=HRESULT(STDMETHODCALLTYPE*)(IDXGIFactory*,IUnknown*,DXGI_SWAP_CHAIN_DESC*,IDXGISwapChain**);
using CreateHwnd=HRESULT(STDMETHODCALLTYPE*)(IDXGIFactory2*,IUnknown*,HWND,const DXGI_SWAP_CHAIN_DESC1*,const DXGI_SWAP_CHAIN_FULLSCREEN_DESC*,IDXGIOutput*,IDXGISwapChain1**);
using CreateCore=HRESULT(STDMETHODCALLTYPE*)(IDXGIFactory2*,IUnknown*,IUnknown*,const DXGI_SWAP_CHAIN_DESC1*,IDXGIOutput*,IDXGISwapChain1**);
using CreateComposition=HRESULT(STDMETHODCALLTYPE*)(IDXGIFactory2*,IUnknown*,const DXGI_SWAP_CHAIN_DESC1*,IDXGIOutput*,IDXGISwapChain1**);
static Create originalCreate=nullptr;
static CreateHwnd originalHwnd=nullptr;
static CreateCore originalCore=nullptr;
static CreateComposition originalComposition=nullptr;
static HRESULT STDMETHODCALLTYPE create(IDXGIFactory* f,IUnknown* q,DXGI_SWAP_CHAIN_DESC* d,IDXGISwapChain** out){
    const HRESULT hr=originalCreate(f,q,d,out);created(hr,SUCCEEDED(hr)&&out?*out:nullptr,q);return hr;}
static HRESULT STDMETHODCALLTYPE hwnd(IDXGIFactory2* f,IUnknown* q,HWND w,const DXGI_SWAP_CHAIN_DESC1* d,const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* full,IDXGIOutput* restrictTo,IDXGISwapChain1** out){
    const HRESULT hr=originalHwnd(f,q,w,d,full,restrictTo,out);created(hr,SUCCEEDED(hr)&&out?*out:nullptr,q);return hr;}
static HRESULT STDMETHODCALLTYPE core(IDXGIFactory2* f,IUnknown* q,IUnknown* window,const DXGI_SWAP_CHAIN_DESC1* d,IDXGIOutput* restrictTo,IDXGISwapChain1** out){
    const HRESULT hr=originalCore(f,q,window,d,restrictTo,out);created(hr,SUCCEEDED(hr)&&out?*out:nullptr,q);return hr;}
static HRESULT STDMETHODCALLTYPE composition(IDXGIFactory2* f,IUnknown* q,const DXGI_SWAP_CHAIN_DESC1* d,IDXGIOutput* restrictTo,IDXGISwapChain1** out){
    const HRESULT hr=originalComposition(f,q,d,restrictTo,out);created(hr,SUCCEEDED(hr)&&out?*out:nullptr,q);return hr;}
static bool install(Log log=nullptr) {
    report=log;
    HMODULE dxgi=LoadLibraryW(L"dxgi.dll"); // Hook targets must remain loaded.
    using Factory=HRESULT(WINAPI*)(REFIID,void**);
    auto factory=dxgi?reinterpret_cast<Factory>(GetProcAddress(dxgi,"CreateDXGIFactory1")):nullptr;
    IDXGIFactory2 *proxy=nullptr,*f=nullptr;
    if(!factory || FAILED(factory(IID_PPV_ARGS(&proxy))))return false;
    static_cast<IUnknown*>(native(proxy))->QueryInterface(IID_PPV_ARGS(&f));proxy->Release();
    if(!f)return false;
    void** vt=*reinterpret_cast<void***>(f);
    NativeFactoryImage image;
    if(!image.open(vt)){if(report)report("PRESENT QUEUE: native DXGI factory provenance unavailable; mirror writes withheld");f->Release();return false;}
    struct Hook{UINT slot;void* detour;void** original;};
    Hook hooks[]={{10,(void*)create,(void**)&originalCreate},{15,(void*)hwnd,(void**)&originalHwnd},
                  {16,(void*)core,(void**)&originalCore},{24,(void*)composition,(void**)&originalComposition}};
    bool all=true;unsigned queued=0;
    for(const auto& h:hooks){void* target=image.method(&vt[h.slot]);
        MH_STATUS st=target?MH_CreateHook(target,h.detour,h.original):MH_ERROR_UNSUPPORTED_FUNCTION;
        if(st==MH_OK){st=MH_QueueEnableHook(target);if(st==MH_OK)++queued;}
        if(report)report("PRESENT QUEUE: native factory slot %u hook %s (wrapped=%d)",h.slot,MH_StatusToString(st),target!=vt[h.slot]);
        all=all && st==MH_OK;}
    f->Release();
    if(queued){const auto status=MH_ApplyQueued();all=all && status==MH_OK;}
    return all;
}
} // namespace swapchain_queue
