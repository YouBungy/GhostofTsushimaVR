// Offline only. Map the verified retail image strictly as data for real unwind
// metadata/code bytes. The only device removed is the test's software WARP device.
#include "../mod/src/gpu_first_fault.h"
#include <dxgi1_4.h>
#include <cassert>
#include <vector>
#include <fstream>
#include <string>
#include <thread>
#include <filesystem>
namespace ff=gpu_first_fault;
int wmain(int argc,wchar_t** argv){
    assert(argc==4);const bool pipeline=!wcscmp(argv[3],L"pipeline");
    const bool graphics=!wcscmp(argv[3],L"graphics");
    HANDLE src=CreateFileW(argv[1],GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);assert(src!=INVALID_HANDLE_VALUE);
    HANDLE mapping=CreateFileMappingW(src,nullptr,PAGE_READONLY|SEC_IMAGE_NO_EXECUTE,0,0,nullptr);assert(mapping);
    auto* image=(unsigned char*)MapViewOfFile(mapping,FILE_MAP_READ,0,0,0);assert(image);
    auto* nt=(IMAGE_NT_HEADERS64*)(image+((IMAGE_DOS_HEADER*)image)->e_lfanew);assert(nt->FileHeader.TimeDateStamp==1794302536u);
    const uintptr_t base=(uintptr_t)image;
    auto reloc=[&](uintptr_t a){return a>=base&&a-base<nt->OptionalHeader.SizeOfImage?a:base+(a-nt->OptionalHeader.ImageBase);};
    const auto& dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    auto* table=(RUNTIME_FUNCTION*)(image+dir.VirtualAddress);
    assert(RtlAddFunctionTable(table,dir.Size/sizeof(*table),base));
    uintptr_t engineVT[64]{},driverVT[4]{};
    for(auto i:{0xf0,0x190})engineVT[i/8]=reloc(*(uintptr_t*)(image+0x110cc50+i));
    assert(engineVT[0xf0/8]==base+0x43b7c0&&engineVT[0x190/8]==base+0x43c120);
    IDXGIFactory4* dxgi=nullptr;IDXGIAdapter* warp=nullptr;ID3D12Device5* dev=nullptr;
    assert(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&dxgi))));
    assert(SUCCEEDED(dxgi->EnumWarpAdapter(IID_PPV_ARGS(&warp))));
    assert(SUCCEEDED(D3D12CreateDevice(warp,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&dev))));
    dxgi->Release();warp->Release();
    unsigned char wrapper[0x178]{},driver[0x58]{};
    *(uintptr_t**)wrapper=engineVT;*(uintptr_t**)driver=driverVT;*(unsigned*)(wrapper+0x160)=3;
    *(unsigned char**)(wrapper+0x168)=driver;*(ID3D12Device5**)(driver+0x38)=dev;
    std::filesystem::create_directories(argv[2]);ff::start(argv[2]);
    alignas(16) unsigned char stack[4096]{};
    const auto sp=(uintptr_t)(stack+128);const auto callerSP=sp+8;const auto returnSlot=callerSP+0x4e0+7*8;
    *(uintptr_t*)sp=base+0x436bd8;*(uintptr_t*)returnSlot=base+(graphics?0x4f730d:pipeline?0x4f70f0:0x50141f);
    *(uintptr_t*)(returnSlot-8)=0x887a0005;*(uintptr_t*)(returnSlot-24)=0x887a0005;
    *(uintptr_t*)(returnSlot-48)=2;
    unsigned char bytecode[64]={'D','X','B','C'};
    for(unsigned i=0;i<16;++i)bytecode[4+i]=(unsigned char)i;
    *(unsigned*)(bytecode+24)=sizeof bytecode;
    auto* pso=(D3D12_COMPUTE_PIPELINE_STATE_DESC*)(returnSlot+8+0x30);
    pso->CS={bytecode,sizeof bytecode};pso->NodeMask=3;
    if(graphics){
        *(uintptr_t*)(returnSlot+0x18)=0x887a0005;
        auto* color=(D3D12_GRAPHICS_PIPELINE_STATE_DESC*)(returnSlot+8+0x30);
        *color={};
        color->NumRenderTargets=1;
        color->RTVFormats[0]=DXGI_FORMAT_R10G10B10A2_UNORM;
        color->SampleDesc.Count=1;
    }
    CONTEXT cx{};cx.Rip=base+0x43c120;cx.Rsp=sp;cx.Rbp=callerSP+0x100;cx.Rsi=(uintptr_t)wrapper;cx.R14=0x887a0001;
    EXCEPTION_RECORD er{};er.NumberParameters=2;er.ExceptionCode=EXCEPTION_ACCESS_VIOLATION;er.ExceptionInformation[0]=1;
    EXCEPTION_POINTERS ep{&er,&cx};
    cx.R14=123;ff::nativeTerminal(&ep,base,nt->OptionalHeader.SizeOfImage,(uintptr_t)engineVT,(uintptr_t)driverVT,true,true);
    assert(!ff::terminalSeen&&!ff::scheduled);cx.R14=0x887a0001;
    std::thread watch([]{ff::workerWait(3000);});dev->RemoveDevice();assert(FAILED(dev->GetDeviceRemovedReason()));
    ff::nativeTerminal(&ep,base,nt->OptionalHeader.SizeOfImage,(uintptr_t)engineVT,(uintptr_t)driverVT,true,pipeline);
    watch.join();dev->Release();assert(ff::terminalSeen&&ff::scheduled);
    std::vector<D3D12_AUTO_BREADCRUMB_OP> ops(65536,D3D12_AUTO_BREADCRUMB_OP_DRAWINSTANCED);
    ops[1]=D3D12_AUTO_BREADCRUMB_OP_DISPATCH;
    UINT done=65537;D3D12_DRED_BREADCRUMB_CONTEXT ctx{65537,L"C:\\Use" L"rs\\testuser\\fx\\Smoke"};
    D3D12_AUTO_BREADCRUMB_NODE1 n{};n.BreadcrumbCount=65539;n.pLastBreadcrumbValue=&done;n.pCommandHistory=ops.data();
    n.BreadcrumbContextsCount=1;n.pBreadcrumbContexts=&ctx;n.pNext=&n;
    ff::breadcrumbs(&n,GetTickCount64()+1000);
    CloseHandle(ff::file.exchange(INVALID_HANDLE_VALUE));std::ifstream out(std::filesystem::path(argv[2])/L"gpu-first-fault.log");
    std::string s((std::istreambuf_iterator<char>(out)),{});
    assert(s.find("GOTVR_GPU_FIRST_FAULT v1 pid=")==0&&s.find("gameStartFiletime=")!=s.npos);
    assert(s.find(pipeline?"CPU_TERMINAL mode=flat":"CPU_TERMINAL mode=vr")!=s.npos);
    assert(s.find(graphics?"api=CreateGraphicsPipelineState hresult=0x887a0005":pipeline?"api=CreateComputePipelineState hresult=0x887a0005":"api=CreateCommandAllocator hresult=0x887a0005")!=s.npos);
    assert(s.find(graphics?"colorCount=1 color0=24 depth=0 samples=1":pipeline?"shaderDxbc=000102030405060708090a0b0c0d0e0f bytecodeBytes=64":"engineListType=2")!=s.npos);
    assert(s.find("DRED_FINISHED")!=s.npos&&s.find("DRED_INTERFACE version=2")!=s.npos);
    assert(s.find("index=65537 id=6 name=Dispatch nextUnconfirmed=1")!=s.npos&&s.find("label=Smoke")!=s.npos&&s.find("testuser")==s.npos);
    assert(s.find("RUNTIME_HISTORY ")!=s.npos);
    assert(s.size()<ff::limit);
    assert(RtlDeleteFunctionTable(table));UnmapViewOfFile(image);CloseHandle(mapping);CloseHandle(src);
    puts("PASS real retail unwind and HRESULT, strict original-device path, real removed software device/DRED2, ring wrap, private label");
}
