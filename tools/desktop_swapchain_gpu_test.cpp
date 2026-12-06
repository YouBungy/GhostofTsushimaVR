#include <windows.h>
#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <cstdarg>
#include "../mod/src/desktop_mirror.h"
#include "../mod/src/swapchain_queue.h"
#include "../mod/src/gpu_fault.h"

static void logLine(const char* fmt,...){va_list args;va_start(args,fmt);vprintf(fmt,args);va_end(args);puts("");}

static void check(HRESULT hr, const char* label) {
    if (FAILED(hr)) { std::printf("FAIL %s: %08lx\n", label, (unsigned long)hr); std::exit(1); }
}
#define HR(call) check((call), #call)
static void transition(ID3D12GraphicsCommandList* cl, ID3D12Resource* r,
                       D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
    D3D12_RESOURCE_BARRIER b{}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition = {r, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, before, after};
    cl->ResourceBarrier(1, &b);
}
static swapchain_queue::CreateHwnd nativeCreate=nullptr;
static ID3D12CommandQueue* internalPresentQueue=nullptr;
// Model Streamline's real integration: patch DXGI's factory vtable, accept the
// application's queue, then call native DXGI directly with a different queue.
static HRESULT STDMETHODCALLTYPE interposedCreate(IDXGIFactory2* f,IUnknown*,HWND w,
    const DXGI_SWAP_CHAIN_DESC1* d,const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* full,IDXGIOutput* output,IDXGISwapChain1** sc){
    return nativeCreate(f,internalPresentQueue,w,d,full,output,sc);
}
// Model an overlay (Steam's gameoverlayrenderer64) hooking ResizeBuffers1 on the
// DXGI swapchain class: by patching the shared vtable, or the method body.
static swapchain_queue::Resize1 overlayNext=nullptr;static int overlayCalls=0;
static HRESULT STDMETHODCALLTYPE overlayResize1(IDXGISwapChain3* sc,UINT n,UINT w,UINT h,DXGI_FORMAT f,UINT flags,const UINT* masks,IUnknown* const* qs){
    ++overlayCalls;return overlayNext(sc,n,w,h,f,flags,masks,qs);
}
int main(int argc, char** argv) {
    const bool lateInterposed=argc>1 && std::strcmp(argv[1],"--late-interposed-queue")==0;
    const bool overlayVtable=argc>1 && std::strcmp(argv[1],"--late-overlay-vtable")==0;
    const bool overlayInline=argc>1 && std::strcmp(argv[1],"--late-overlay-inline")==0;
    const bool late=lateInterposed || overlayVtable || overlayInline || (argc>1 && std::strcmp(argv[1],"--late-queue")==0);
    const bool interposed=lateInterposed || (argc>1 && std::strcmp(argv[1],"--interposed-creation")==0);
    const bool oldInterposed=argc>1 && std::strcmp(argv[1],"--interposed-creation-old")==0;
    const bool verified = late || interposed || (argc > 1 && std::strcmp(argv[1], "--verified-queue") == 0);
    const bool readOnly = argc > 1 && std::strcmp(argv[1], "--unverified-read-only") == 0;
    const bool stale = argc > 1 && std::strcmp(argv[1], "--stale-buffer") == 0;
    const bool guardStale = argc > 1 && std::strcmp(argv[1], "--guard-stale-buffer") == 0;
    const bool separateQueue = verified || oldInterposed || readOnly || (argc > 1 && std::strcmp(argv[1], "--separate-queue") == 0);
    if(MH_Initialize()!=MH_OK)return 6;
    gpu_fault::configure(true,logLine);
    ID3D12Debug* debug = nullptr;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) {
        debug->EnableDebugLayer(); debug->Release(); std::puts("Debug layer enabled");
    } else std::puts("Debug layer unavailable");
    ID3D12Device* dev = nullptr;
    HR(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev)));
    ID3D12InfoQueue* info = nullptr; dev->QueryInterface(IID_PPV_ARGS(&info));
    ID3D12CommandQueue *q = nullptr, *writer = nullptr;
    D3D12_COMMAND_QUEUE_DESC qd{};
    HR(dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&q)));
    if (separateQueue) HR(dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&writer)));
    else { writer = q; writer->AddRef(); }
    IDXGIFactory4* factory = nullptr; HR(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)));
    if(interposed||oldInterposed){
        auto** vt=*reinterpret_cast<void***>(factory);nativeCreate=reinterpret_cast<swapchain_queue::CreateHwnd>(vt[15]);
        internalPresentQueue=writer;DWORD protection=0;
        if(!VirtualProtect(&vt[15],sizeof(void*),PAGE_READWRITE,&protection))return 10;
        vt[15]=reinterpret_cast<void*>(interposedCreate);VirtualProtect(&vt[15],sizeof(void*),protection,&protection);
        if(oldInterposed){
            if(MH_CreateHook((void*)interposedCreate,(void*)swapchain_queue::hwnd,(void**)&swapchain_queue::originalHwnd)!=MH_OK ||
               MH_EnableHook((void*)interposedCreate)!=MH_OK)return 11;
        }
    }
    if(!late && !oldInterposed && !swapchain_queue::install(logLine))return 6;
    const wchar_t* cls = L"GoTVR swapchain fixture";
    WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = cls;
    RegisterClassW(&wc);
    HWND window = CreateWindowExW(0, cls, L"GoTVR GPU fixture", WS_OVERLAPPEDWINDOW,
                                  0, 0, 128, 128, nullptr, nullptr, wc.hInstance, nullptr);
    if (!window) return 2; // Deliberately never shown or focused.
    DXGI_SWAP_CHAIN_DESC1 desc{}; desc.Width = desc.Height = 64;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; desc.BufferCount = 3;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1* base = nullptr;
    HR(factory->CreateSwapChainForHwnd(late?writer:q, window, &desc, nullptr, nullptr, &base));
    IDXGISwapChain3* sc = nullptr; HR(base->QueryInterface(IID_PPV_ARGS(&sc))); base->Release();
    if(late){
        if(swapchain_queue::get(sc))return 13;
        puts("Negative control: creation-only capture missed the existing swapchain");
        if(!swapchain_queue::install(logLine))return 14;
        if(overlayVtable||overlayInline){
            void** vt=*reinterpret_cast<void***>(sc);void* target=vt[39];
            if(overlayVtable){DWORD prot=0;if(!VirtualProtect(&vt[39],sizeof(void*),PAGE_READWRITE,&prot))return 16;
                overlayNext=reinterpret_cast<swapchain_queue::Resize1>(vt[39]);vt[39]=reinterpret_cast<void*>(overlayResize1);VirtualProtect(&vt[39],sizeof(void*),prot,&prot);}
            else if(MH_CreateHook(target,(void*)overlayResize1,(void**)&overlayNext)!=MH_OK || MH_EnableHook(target)!=MH_OK)return 16;
            // Control: ordinary callers do reach the overlay hook.
            {IUnknown* qs[]={writer,writer,writer};const UINT masks[]={1,1,1};overlayCalls=0;
             HR(sc->ResizeBuffers1(3,64,64,desc.Format,0,masks,qs));if(overlayCalls!=1)return 17;}
            overlayCalls=0;const bool ok=swapchain_queue::recover(sc);
            std::printf("Overlay %s hook: late recovery %s, overlay calls during calibration %d\n",overlayVtable?"vtable":"inline",ok?"verified":"refused",overlayCalls);
            if(overlayCalls!=0)return 18;
            if(overlayVtable){if(!ok)return 19;DWORD prot=0;VirtualProtect(&vt[39],sizeof(void*),PAGE_READWRITE,&prot);
                vt[39]=reinterpret_cast<void*>(overlayNext);VirtualProtect(&vt[39],sizeof(void*),prot,&prot);}
            else{if(ok)return 20;if(MH_DisableHook(target)!=MH_OK)return 21;
                if(!swapchain_queue::recover(sc))return 22;puts("Inline control: the unhooked method recovers");}
        } else if(!swapchain_queue::recover(sc))return 14;
    }
    ID3D12CommandAllocator* alloc = nullptr;
    HR(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc)));
    ID3D12GraphicsCommandList* cl = nullptr;
    HR(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&cl)));
    HR(cl->Close());
    cl->SetName(L"GoTVR controlled swapchain GPU fixture");
    gpu_fault::bind(sc,cl);gpu_fault::install(q,cl);
    ID3D12Fence* fence = nullptr; HR(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr); UINT64 serial = 0;
    auto submit = [&](ID3D12CommandQueue* queue) {
        HR(cl->Close()); ID3D12CommandList* lists[] = {cl}; queue->ExecuteCommandLists(1, lists);
        HR(queue->Signal(fence, ++serial)); HR(fence->SetEventOnCompletion(serial, event));
        if (WaitForSingleObject(event, 5000) != WAIT_OBJECT_0) std::exit(3);
        if (fence->GetCompletedValue() == UINT64_MAX) {
            std::printf("Device removed %08lx\n", (unsigned long)dev->GetDeviceRemovedReason());
            gpu_fault::capture(dev,dev->GetDeviceRemovedReason(),"controlled fixture");std::exit(4);
        }
    };
    ID3D12Resource* eye = nullptr;
    D3D12_RESOURCE_DESC td{}; td.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    td.Width = td.Height = 64; td.DepthOrArraySize = td.MipLevels = 1;
    td.Format = desc.Format; td.SampleDesc.Count = 1;
    td.Flags = D3D12_RESOURCE_FLAG_ALLOW_SIMULTANEOUS_ACCESS | D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    HR(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_SHARED, &td,
        D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&eye)));
    ID3D12DescriptorHeap* heap = nullptr;
    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; hd.NumDescriptors = 1;
    HR(dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&heap)));
    const auto rtv = heap->GetCPUDescriptorHandleForHeapStart();
    unsigned indexMask = 0;
    for (int frame = 0; frame < 12; ++frame) {
        if(frame==4){gpu_fault::clear();HR(sc->ResizeBuffers(2,64,64,desc.Format,0));
            if(!(late?swapchain_queue::recover(sc):swapchain_queue::resized(sc)))return 7;gpu_fault::bind(sc,cl);}
        if(frame==8){IUnknown* qs[]={verified?writer:q,q,verified?writer:q};const UINT masks[]={1,1,1};
            gpu_fault::clear();HR(sc->ResizeBuffers1(3,64,64,desc.Format,0,masks,qs));
            if(!(late?swapchain_queue::recover(sc):swapchain_queue::resized(sc,qs)))return 8;gpu_fault::bind(sc,cl);}
        const UINT idx = sc->GetCurrentBackBufferIndex(); indexMask |= 1u << idx;
        ID3D12Resource* bb = nullptr; HR(sc->GetBuffer(idx, IID_PPV_ARGS(&bb)));
        ID3D12CommandQueue* captured=swapchain_queue::get(bb);
        if(!captured)return 9;
        if(late && !swapchain_queue::sameObject(captured,frame>=8 && idx==1?q:writer))return 15;
        if((interposed||oldInterposed)&&frame==0){
            const bool correct=swapchain_queue::sameObject(captured,internalPresentQueue);
            std::printf("Interposed creation: application queue=%p actual present queue=%p captured=%p correct=%d\n",q,internalPresentQueue,captured,correct);
            if(correct!=interposed)return 12;
        }
        // A separate fallback queue is deliberately supplied. Production must
        // select the captured queue for this buffer, including ResizeBuffers1.
        auto* renderQueue=oldInterposed?internalPresentQueue:(verified?captured:q);
        auto* mirrorQueue=(verified||oldInterposed)?captured:writer;
        HR(alloc->Reset()); HR(cl->Reset(alloc, nullptr));
        dev->CreateRenderTargetView(bb, nullptr, rtv);
        transition(cl, bb, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        const float color[] = {.25f, .5f, .75f, 1.f}; cl->ClearRenderTargetView(rtv, color, 0, nullptr);
        transition(cl, bb, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
        submit(renderQueue);
        if(stale||guardStale)HR(sc->Present(0,0)); // Simulate a concurrent presenter.
        HR(alloc->Reset()); HR(cl->Reset(alloc, nullptr));
        D3D12_TEXTURE_COPY_LOCATION dst{eye,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,{}};
        D3D12_TEXTURE_COPY_LOCATION src{bb,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,{}};
        cl->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
        if (!readOnly && !desktop_mirror::draw(dev,cl,eye,bb,frame%3,9.f/16.f,16.f/9.f,D3D12_RESOURCE_STATE_COPY_DEST)) return 5;
        if(guardStale && sc->GetCurrentBackBufferIndex()!=idx){
            HR(cl->Close());puts("PASS stale desktop buffer: command list discarded before submission");
            bb->Release();captured->Release();continue;}
        submit(mirrorQueue); HR(sc->Present(0, 0)); bb->Release();captured->Release();
    }
    unsigned errors = 0;
    if (info) for (UINT64 i = 0; i < info->GetNumStoredMessages(); ++i) {
        SIZE_T bytes = 0; info->GetMessage(i, nullptr, &bytes); std::vector<char> data(bytes);
        auto* msg = reinterpret_cast<D3D12_MESSAGE*>(data.data());
        if (SUCCEEDED(info->GetMessage(i, msg, &bytes)) && msg->Severity <= D3D12_MESSAGE_SEVERITY_WARNING) {
            std::printf("D3D12 %d: %s\n", (int)msg->ID, msg->pDescription);
            if (msg->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) ++errors;
        }
    }
    const HRESULT removed = dev->GetDeviceRemovedReason();
    std::printf("%s actual flip-chain capture/mirror; queue=%s; buffers=%x; removed=%08lx; errors=%u\n",
        SUCCEEDED(removed) && !errors ? "PASS" : "FAIL", verified ? "verified (wrong fallback rejected)" : readOnly ? "unverified (mirror withheld)" : separateQueue ? "separate" : "creation", indexMask,
        (unsigned long)removed, errors);
    gpu_fault::clear();sc->Release(); DestroyWindow(window);
    return FAILED(removed) || errors ? 1 : 0;
}
