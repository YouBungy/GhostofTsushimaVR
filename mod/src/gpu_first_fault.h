#pragma once
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <windows.h>
#include <d3d12.h>
#include <d3d12sdklayers.h>

// Fault-only evidence. The exception thread owns the engine's device at its
// deliberate terminal instruction. Transfer one COM reference to the existing
// crash watcher; no device creation, GPU work, hooking or debugger activation.
namespace gpu_first_fault {
static wchar_t path[MAX_PATH]{};
static std::atomic<HANDLE> file{INVALID_HANDLE_VALUE};
static std::atomic<bool> opening{false},scheduled{false},terminalSeen{false};
static std::atomic<unsigned> bytesWritten{0};
static std::atomic<ID3D12Device*> retained{nullptr};
static HANDLE wake=nullptr,complete=nullptr;
constexpr unsigned limit=65536;
static unsigned long long ft(FILETIME value){return (static_cast<unsigned long long>(value.dwHighDateTime)<<32)|value.dwLowDateTime;}
static void start(const wchar_t* dir){
    if(!dir||swprintf(path,MAX_PATH,L"%ls\\gpu-first-fault.log",dir)<0){path[0]=0;return;}
    wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    complete=CreateEventW(nullptr,TRUE,FALSE,nullptr);
}
static void line(const char* fmt,...){
    HANDLE f=file.load(std::memory_order_acquire);if(f==INVALID_HANDLE_VALUE)return;
    char text[768];va_list ap;va_start(ap,fmt);const int n=vsnprintf(text,sizeof(text)-2,fmt,ap);va_end(ap);
    if(n<0)return;const unsigned len=(unsigned)n<sizeof(text)-2?(unsigned)n:sizeof(text)-3;
    text[len]='\r';text[len+1]='\n';
    if(bytesWritten.fetch_add(len+2,std::memory_order_relaxed)+len+2>limit)return;
    DWORD written=0;WriteFile(f,text,len+2,&written,nullptr);
}
static void open(){
    if(!path[0])return;
    if(opening.exchange(true,std::memory_order_acq_rel)){
        const auto end=GetTickCount64()+16;
        while(file.load(std::memory_order_acquire)==INVALID_HANDLE_VALUE&&GetTickCount64()<end)SwitchToThread();
        return;
    }
    const auto f=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return;
    FILETIME now{},beg{},end{},kernel{},user{};GetSystemTimeAsFileTime(&now);
    GetProcessTimes(GetCurrentProcess(),&beg,&end,&kernel,&user);
    char header[200];const int n=snprintf(header,sizeof header,
        "GOTVR_GPU_FIRST_FAULT v1 pid=%lu utc_filetime=%llu tick_ms=%llu gameStartFiletime=%llu\r\n",
        GetCurrentProcessId(),ft(now),GetTickCount64(),ft(beg));
    DWORD written=0;if(n>0)WriteFile(f,header,(DWORD)n,&written,nullptr);
    bytesWritten=(unsigned)written;file.store(f,std::memory_order_release);
}
static bool read(const void* src,void* dst,size_t size){
    SIZE_T got=0;return src&&ReadProcessMemory(GetCurrentProcess(),src,dst,size,&got)&&got==size;
}
template<class T> static T value(const void* address){T result{};read(address,&result,sizeof(result));return result;}
static const void* at(uintptr_t p,uintptr_t offset){return p<=UINTPTR_MAX-offset?reinterpret_cast<void*>(p+offset):nullptr;}
// Runtime/driver labels can contain paths. Keep a printable basename and no control characters.
static void label(char (&out)[97],const char* a,const wchar_t* w){
    unsigned n=0;
    for(unsigned i=0;i<256&&(a||w);++i){
        unsigned c=0;
        if(w){wchar_t x;if(!read(w+i,&x,sizeof x))break;c=x;}
        else{unsigned char x;if(!read(a+i,&x,1))break;c=x;}
        if(!c)break;
        if(c=='/'||c=='\\'){n=0;continue;}
        if(n<sizeof(out)-1)out[n++]=c>=32&&c<127?(char)c:'?';
    }
    out[n]=0;
}
static void schedule(ID3D12Device* dev,const char* source,HRESULT reason){
    if(!dev||!wake||!complete||scheduled.exchange(true,std::memory_order_acq_rel))return;
    // Caller owns the device for this callback. AddRef here only transfers
    // lifetime; all driver diagnostics and Release run off the reporting thread.
    dev->AddRef();
    line("DEVICE_OBSERVED source=%s reason=0x%08lx tick_ms=%llu tid=%lu",source,(unsigned long)reason,GetTickCount64(),GetCurrentThreadId());
    retained.store(dev,std::memory_order_release);SetEvent(wake);
}
static void observed(ID3D12Device* dev,HRESULT reason,const char* where){
    if(!dev||!FAILED(reason))return;open();schedule(dev,where,reason);
}
static void allocations(const D3D12_DRED_ALLOCATION_NODE1* p,bool freed,ULONGLONG until){
    for(unsigned n=0;p&&n<12&&GetTickCount64()<until;++n){
        D3D12_DRED_ALLOCATION_NODE1 node{};if(!read(p,&node,sizeof node))break;
        char name[97];label(name,node.ObjectNameA,node.ObjectNameW);
        line("ALLOCATION freed=%d type=%u name=%s",freed,(unsigned)node.AllocationType,name);
        if(node.pNext==p)break;p=node.pNext;
    }
}
static const char* opName(UINT op){
    switch(op){
    case 0:return "SetMarker";case 1:return "BeginEvent";case 2:return "EndEvent";
    case 3:return "DrawInstanced";case 4:return "DrawIndexedInstanced";case 5:return "ExecuteIndirect";
    case 6:return "Dispatch";case 7:return "CopyBufferRegion";case 8:return "CopyTextureRegion";
    case 9:return "CopyResource";case 0xa:return "CopyTiles";case 0xb:return "ResolveSubresource";
    case 0xc:return "ClearRenderTargetView";case 0xd:return "ClearUnorderedAccessView";
    case 0xe:return "ClearDepthStencilView";case 0xf:return "ResourceBarrier";case 0x10:return "ExecuteBundle";
    case 0x11:return "Present";case 0x13:return "BeginSubmission";case 0x14:return "EndSubmission";
    case 0x22:return "DispatchRays";case 0x2a:return "DispatchMesh";default:return "other";
    }
}
static void breadcrumbs(const D3D12_AUTO_BREADCRUMB_NODE1* p,ULONGLONG until){
    unsigned nodes=0,unfinished=0;bool partial=false;
    while(p&&nodes<48&&GetTickCount64()<until){
        D3D12_AUTO_BREADCRUMB_NODE1 n{};if(!read(p,&n,sizeof n)){partial=true;break;}
        UINT done=0;const bool progress=read(n.pLastBreadcrumbValue,&done,sizeof done)&&done<=n.BreadcrumbCount;
        char list[97],queue[97];label(list,n.pCommandListDebugNameA,n.pCommandListDebugNameW);
        label(queue,n.pCommandQueueDebugNameA,n.pCommandQueueDebugNameW);
        line("BREADCRUMB node=%u list=%p queue=%p listName=%s queueName=%s progressKnown=%d completed=%u total=%u",
             nodes,(void*)n.pCommandList,(void*)n.pCommandQueue,list,queue,progress,done,n.BreadcrumbCount);
        if(progress&&done<n.BreadcrumbCount){
            ++unfinished;
            // DRED stores only its last 65,536 recorded operations. A marker
            // adjacent to GPU progress is evidence, never an exact root cause.
            const UINT oldest=n.BreadcrumbCount>65536?n.BreadcrumbCount-65536:0;
            const UINT first=done>3?done-3:0;const UINT start=oldest>first?oldest:first;
            for(uint64_t i=start;i<n.BreadcrumbCount&&i<static_cast<uint64_t>(done)+4&&n.pCommandHistory;++i){
                D3D12_AUTO_BREADCRUMB_OP op{};if(!read(n.pCommandHistory+(i%65536),&op,sizeof op))break;
                line("OP node=%u index=%llu id=%u name=%s nextUnconfirmed=%d",nodes,(unsigned long long)i,(unsigned)op,opName((UINT)op),i==done);
            }
            for(UINT j=0;n.pBreadcrumbContexts&&j<n.BreadcrumbContextsCount&&j<128&&GetTickCount64()<until;++j){
                D3D12_DRED_BREADCRUMB_CONTEXT c{};if(!read(n.pBreadcrumbContexts+j,&c,sizeof c))break;
                if(c.BreadcrumbIndex<start||(uint64_t)c.BreadcrumbIndex>=(uint64_t)done+4)continue;
                char name[97];label(name,nullptr,c.pContextString);line("CONTEXT node=%u index=%u label=%s",nodes,c.BreadcrumbIndex,name);
            }
        }
        ++nodes;if(n.pNext==p){partial=true;break;}p=n.pNext;
    }
    line("BREADCRUMB_SUMMARY nodes=%u unfinished=%u partial=%d",nodes,unfinished,partial||p!=nullptr);
}
static void query(ID3D12Device* dev){
    const auto until=GetTickCount64()+650;
    // A Streamline proxy may omit optional diagnostics. Its documented base
    // interface identifies this same native device, without enumerating GPUs.
    static const GUID baseIID={0xadec44e2,0x61f0,0x45c3,{0xad,0x9f,0x1b,0x37,0x37,0x92,0x84,0xff}};
    struct NativeRef{ID3D12Device* p=nullptr;~NativeRef(){if(p)p->Release();}} native;
    IUnknown* unwrapped=nullptr;
    if(SUCCEEDED(dev->QueryInterface(baseIID,(void**)&unwrapped))&&unwrapped){
        unwrapped->QueryInterface(IID_PPV_ARGS(&native.p));unwrapped->Release();
        if(native.p)dev=native.p;
    }
    const auto rr=dev->GetDeviceRemovedReason();const auto luid=dev->GetAdapterLuid();
    line("DRED_SOURCE originalGameDevice=1 removedReason=0x%08lx luid=%08lx:%08lx",(unsigned long)rr,(unsigned long)luid.HighPart,luid.LowPart);
    if(!FAILED(rr)){line("DRED_RESULT game device reports healthy");return;}
    ID3D12DeviceRemovedExtendedData2* latest=nullptr;ID3D12DeviceRemovedExtendedData1* d=nullptr;
    const HRESULT qi2=dev->QueryInterface(IID_PPV_ARGS(&latest));HRESULT qi1=qi2;
    if(SUCCEEDED(qi2)&&latest)d=latest;
    else qi1=dev->QueryInterface(IID_PPV_ARGS(&d));
    line("DRED_INTERFACE version=%d query2=0x%08lx query1=0x%08lx",latest?2:(d?1:0),(unsigned long)qi2,(unsigned long)qi1);
    if(!d){line("DRED_RESULT output interfaces unavailable");return;}
    D3D12_DRED_PAGE_FAULT_OUTPUT1 basic{};D3D12_DRED_PAGE_FAULT_OUTPUT2 rich{};HRESULT page=E_NOINTERFACE;
    if(latest){
        page=latest->GetPageFaultAllocationOutput2(&rich);
        line("DRED_DEVICE state=%u flags=%u",(unsigned)latest->GetDeviceState(),(unsigned)rich.PageFaultFlags);
        if(SUCCEEDED(page)){basic.PageFaultVA=rich.PageFaultVA;basic.pHeadExistingAllocationNode=rich.pHeadExistingAllocationNode;basic.pHeadRecentFreedAllocationNode=rich.pHeadRecentFreedAllocationNode;}
    }
    if(FAILED(page))page=d->GetPageFaultAllocationOutput1(&basic);
    line("PAGEFAULT hresult=0x%08lx va=0x%llx",(unsigned long)page,(unsigned long long)basic.PageFaultVA);
    if(SUCCEEDED(page)){allocations(basic.pHeadExistingAllocationNode,false,until);allocations(basic.pHeadRecentFreedAllocationNode,true,until);}
    D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT1 out{};const HRESULT bhr=d->GetAutoBreadcrumbsOutput1(&out);
    line("BREADCRUMBS hresult=0x%08lx",(unsigned long)bhr);
    if(SUCCEEDED(bhr))breadcrumbs(out.pHeadAutoBreadcrumbNode,until);
    d->Release();
    ID3D12InfoQueue* info=nullptr;
    if(GetTickCount64()<until&&SUCCEEDED(dev->QueryInterface(IID_PPV_ARGS(&info)))&&info){
        const auto n=info->GetNumStoredMessagesAllowedByRetrievalFilter();unsigned shown=0;
        for(auto i=n;i>0&&n-i<96&&shown<12&&GetTickCount64()<until;--i){
            SIZE_T size=0;
            if(FAILED(info->GetMessage(i-1,nullptr,&size))||size<sizeof(D3D12_MESSAGE)||size>8192)continue;
            alignas(D3D12_MESSAGE) unsigned char data[8192];auto* m=(D3D12_MESSAGE*)data;
            if(SUCCEEDED(info->GetMessage(i-1,m,&size))&&m->Severity<=D3D12_MESSAGE_SEVERITY_WARNING){
                char message[97];label(message,m->pDescription,nullptr);
                line("VALIDATION id=%u severity=%u message=%s",(UINT)m->ID,(UINT)m->Severity,message);++shown;
            }
        }
        line("VALIDATION_SUMMARY stored=%llu warningsReported=%u",n,shown);info->Release();
    }
}
// When DRED is empty, the runtime may still have validation records. This
// layout has been verified on exactly one D3D12Core binary. Read it once on
// the crash worker only. Never copy its arbitrary message text or addresses.
static bool matchedRuntime(uintptr_t base){
    constexpr unsigned char identity[24]={
        0x52,0x53,0x44,0x53,0xde,0xeb,0x52,0xd8,0xe1,0x10,0x79,0xa9,
        0xc6,0xb8,0x28,0x2a,0x9c,0x2e,0xf5,0x22,1,0,0,0};
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 nt{};
    if(!base || !read((void*)base,&dos,sizeof dos) || dos.e_magic!=IMAGE_DOS_SIGNATURE ||
       dos.e_lfanew<0 || dos.e_lfanew>4096 || !read(at(base,dos.e_lfanew),&nt,sizeof nt) ||
       nt.Signature!=IMAGE_NT_SIGNATURE || nt.FileHeader.TimeDateStamp!=0x8d96396b ||
       nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC || nt.OptionalHeader.SizeOfImage!=0x351000 ||
       nt.OptionalHeader.NumberOfRvaAndSizes<=IMAGE_DIRECTORY_ENTRY_DEBUG)return false;
    const auto& debug=nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG];
    if(!debug.VirtualAddress || debug.Size>32*sizeof(IMAGE_DEBUG_DIRECTORY) ||
       debug.VirtualAddress>0x351000-debug.Size)return false;
    for(unsigned i=0;i<debug.Size/sizeof(IMAGE_DEBUG_DIRECTORY);++i){
        IMAGE_DEBUG_DIRECTORY item{};
        unsigned char signature[sizeof identity]{};
        if(read(at(base,debug.VirtualAddress+i*sizeof(item)),&item,sizeof item) &&
           item.Type==IMAGE_DEBUG_TYPE_CODEVIEW && item.SizeOfData>=sizeof signature &&
           item.AddressOfRawData<=0x351000-sizeof signature &&
           read(at(base,item.AddressOfRawData),signature,sizeof signature) &&
           !memcmp(signature,identity,sizeof identity))return true;
    }
    return false;
}
struct RuntimeRecord {
    DWORD code,thread;
    unsigned long long tick,stack[5];
    char text[64];
};
static_assert(sizeof(RuntimeRecord)==120);
static void validationHistory(uintptr_t core,uintptr_t game){
    if(!matchedRuntime(core)){line("RUNTIME_HISTORY unavailable=unverified_layout");return;}
    RuntimeRecord records[33]{};
    if(!read(at(core,0x310578),records,sizeof records)){
        line("RUNTIME_HISTORY unavailable=unreadable");return;
    }
    const auto image=value<IMAGE_DOS_HEADER>((void*)game);
    const auto header=value<IMAGE_NT_HEADERS64>(at(game,image.e_lfanew));
    const auto gameSize=header.Signature==IMAGE_NT_SIGNATURE?header.OptionalHeader.SizeOfImage:0u;
    unsigned used=0;
    for(const auto& row:records){
        if(!row.code || !row.thread || !row.tick)continue;
        unsigned gameSite=0,runtimeSite=0;
        for(auto pc:row.stack){
            if(pc>core && pc-core<0x351000 && !runtimeSite)runtimeSite=unsigned(pc-core);
            if(pc>game && pc-game<gameSize && !gameSite)gameSite=unsigned(pc-game);
        }
        if(!runtimeSite)continue;
        int format=-1;
        if(!memcmp(row.text,"The Format (0x",14)){
            unsigned v=0;
            for(unsigned i=14;i<17;++i){
                const char c=row.text[i];
                if(c==',' && i>14){format=int(v);break;}
                if(c>='0' && c<='9')v=v*16+c-'0';
                else if(c>='A' && c<='F')v=v*16+c-'A'+10;
                else if(c>='a' && c<='f')v=v*16+c-'a'+10;
                else break;
            }
        }
        line("RUNTIME_RECORD code=0x%08lx tid=%lu tick=%llu gameRva=0x%x coreRva=0x%x format=%d",
             row.code,row.thread,row.tick,gameSite,runtimeSite,format);
        ++used;
    }
    line("RUNTIME_HISTORY records=%u",used);
}
static void workerWait(DWORD ms){
    if(!wake){Sleep(ms);return;}
    if(WaitForSingleObject(wake,ms)!=WAIT_OBJECT_0)return;
    auto* dev=retained.exchange(nullptr,std::memory_order_acq_rel);
    if(dev){
        validationHistory(uintptr_t(GetModuleHandleW(L"D3D12Core.dll")),uintptr_t(GetModuleHandleW(nullptr)));
        query(dev);
        dev->Release();
        line("DRED_FINISHED tick_ms=%llu",GetTickCount64());
    }
    if(complete)SetEvent(complete);
}
static void pipelineInput(DWORD64 sp){
    // The matched retail CreateComputePipelineState caller passes RSP+0x30.
    // Its error/report path leaves the descriptor intact. The DXBC checksum
    // identifies the retail shader without reading it all or exporting bytes.
    D3D12_COMPUTE_PIPELINE_STATE_DESC desc{};
    if(!read(at(sp,0x30),&desc,sizeof desc)){line("CPU_COMPUTE input=unavailable");return;}
    unsigned char head[32]{};char hash[33]="unknown";
    if(desc.CS.BytecodeLength>=sizeof head&&desc.CS.BytecodeLength<=64u*1024u*1024u&&
       read(desc.CS.pShaderBytecode,head,sizeof head)&&!memcmp(head,"DXBC",4)){
        UINT size=0;memcpy(&size,head+24,4);
        if(size==desc.CS.BytecodeLength){
            static constexpr char hex[]="0123456789abcdef";
            for(unsigned i=0;i<16;++i){hash[i*2]=hex[head[4+i]>>4];hash[i*2+1]=hex[head[4+i]&15];}
            hash[32]=0;
        }
    }
    line("CPU_COMPUTE nativeCallRva=0x4f708a shaderDxbc=%s bytecodeBytes=%llu rootSignaturePresent=%d nodeMask=0x%x flags=0x%x cachedBytes=%llu",
        hash,(unsigned long long)desc.CS.BytecodeLength,desc.pRootSignature!=nullptr,desc.NodeMask,
        (unsigned)desc.Flags,(unsigned long long)desc.CachedPSO.CachedBlobSizeInBytes);
}
// The game itself dispatches these leaf methods solely from its graphics
// fatal handler. Check its actual call instruction, leaf immediate, stable
// receiver, graphics backend and game-owned device getter before taking a ref.
static void nativeTerminal(const EXCEPTION_POINTERS* ep,uintptr_t base,size_t imageSize,
                           uintptr_t engineVT,uintptr_t driverVT,bool currentBuild,bool flat){
    if(!ep||!ep->ExceptionRecord||!ep->ContextRecord||terminalSeen.load(std::memory_order_acquire))return;
    const auto& r=*ep->ExceptionRecord;const CONTEXT& ctx=*ep->ContextRecord;
    if(r.ExceptionCode!=EXCEPTION_ACCESS_VIOLATION||r.NumberParameters<2||r.ExceptionInformation[0]!=1||
       r.ExceptionInformation[1]!=0||ctx.Rip<base||ctx.Rip-base+12>imageSize)return;
    unsigned char leaf[12]{};static constexpr unsigned char nullWrite[]={0xc7,0x04,0x25,0,0,0,0};
    if(!read((void*)ctx.Rip,leaf,sizeof leaf)||memcmp(leaf,nullWrite,sizeof nullWrite)||leaf[11]!=0xc3)return;
    HRESULT reason=0;memcpy(&reason,leaf+7,sizeof reason);
    if((UINT(reason)&0xffff0000u)!=0x887a0000u||!FAILED(reason)||UINT(ctx.R14)!=UINT(reason))return;
    const auto ret=value<uintptr_t>((void*)ctx.Rsp);
    if(ret<base+6||ret-base>=imageSize)return;
    unsigned char call[6]{};if(!read((void*)(ret-6),call,sizeof call)||call[0]!=0xff||call[1]!=0x90)return;
    unsigned slot=0;memcpy(&slot,call+2,sizeof slot);
    if(slot<0x190||slot>0x1b0||(slot&7)||value<uintptr_t>(at(engineVT,slot))!=ctx.Rip)return;
    if(terminalSeen.exchange(true,std::memory_order_acq_rel))return;
    open();
    line("CPU_TERMINAL mode=%s pid=%lu tid=%lu tick_ms=%llu event=0x%08lx reason=0x%08lx terminalRva=0x%llx nativeReturnRva=0x%llx",
         flat?"flat":"vr",GetCurrentProcessId(),GetCurrentThreadId(),GetTickCount64(),r.ExceptionCode,
         (unsigned long)reason,(unsigned long long)(ctx.Rip-base),(unsigned long long)(ret-base));
    // Unwind the *real* reporter rather than scanning arbitrary stack words.
    // Native callers preserve the HRESULT in different nonvolatile registers.
    CONTEXT caller=ctx;caller.Rip=ret;caller.Rsp+=8;
    DWORD64 module=0,establisher=0;PVOID data=nullptr;
    auto* info=RtlLookupFunctionEntry(ret,&module,nullptr);
    const NT_TIB* tib=reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    const uintptr_t stackLimit=(uintptr_t)tib->StackLimit,stackBase=(uintptr_t)tib->StackBase;
    if(info&&module==base&&caller.Rsp>=stackLimit&&caller.Rsp<stackBase&&stackBase-caller.Rsp>=0x580){
        RtlVirtualUnwind(UNW_FLAG_NHANDLER,module,ret,info,&caller,&data,&establisher,nullptr);
        if(caller.Rip>=base&&caller.Rip-base<imageSize){
            const auto site=caller.Rip-base;
            if(currentBuild && site==0x4f730d){
                // 4f729f takes the descriptor at caller RSP+30. The HRESULT
                // survives in RBX, saved by the native error handler at +18.
                line("CPU_OBSERVER api=CreateGraphicsPipelineState hresult=0x%08x returnRva=0x4f730d evidence=native-unwind",
                     (unsigned)caller.Rbx);
                D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};
                if(read(at(caller.Rsp,0x30),&desc,sizeof desc) && desc.NumRenderTargets<=8)
                    line("CPU_GRAPHICS nativeCallRva=0x4f72a7 colorCount=%u color0=%u depth=%u samples=%u",
                        desc.NumRenderTargets,desc.NumRenderTargets?unsigned(desc.RTVFormats[0]):0u,
                        unsigned(desc.DSVFormat),desc.SampleDesc.Count);
            }else if(currentBuild&&(site==0x50141f||site==0x4f70f0)){
                const bool alloc=site==0x50141f;
                line("CPU_OBSERVER api=%s hresult=0x%08x returnRva=0x%llx evidence=native-unwind",
                     alloc?"CreateCommandAllocator":"CreateComputePipelineState",(unsigned)(alloc?caller.Rbp:caller.Rdi),(unsigned long long)site);
                if(alloc)line("CPU_ALLOCATOR nativeCallRva=0x5013d6 engineListType=%u",(unsigned)caller.R14);
                else pipelineInput(caller.Rsp);
            }else line("CPU_OBSERVER api=unknown returnRva=0x%llx evidence=native-unwind",(unsigned long long)site);
        }
    }
    // At these leaves RSI still holds the handler's original this pointer.
    // Its own +F0 virtual getter loads the driver at +168, then device +38.
    const auto self=ctx.Rsi;
    const auto driver=value<uintptr_t>(at(self,0x168));
    const auto getter=value<uintptr_t>(at(engineVT,0xf0));
    static constexpr unsigned char getDevice[]={0x48,0x8b,0x81,0x68,0x01,0,0,0x48,0x85,0xc0,0x74,0x05,0x48,0x8b,0x40,0x38,0xc3};
    unsigned char actual[sizeof getDevice]{};
    if(value<uintptr_t>((void*)self)!=engineVT||value<unsigned>(at(self,0x160))!=3||
       value<uintptr_t>((void*)driver)!=driverVT||getter<base||getter-base+sizeof actual>imageSize||
       !read((void*)getter,actual,sizeof actual)||memcmp(actual,getDevice,sizeof actual)){
        line("DEVICE_UNAVAILABLE native receiver/getter ownership could not be established");return;
    }
    auto* dev=value<ID3D12Device*>(at(driver,0x38));
    if(!dev){line("DEVICE_UNAVAILABLE native getter returned null");return;}
    schedule(dev,"original native fatal reporter",reason);
    if(scheduled.load(std::memory_order_acquire)&&complete&&WaitForSingleObject(complete,450)!=WAIT_OBJECT_0)
        line("DRED_PENDING terminal wait budget expired; worker may complete before process exits");
}
}
