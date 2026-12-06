// Isolated read-only observation below the particle renderer's batch census.
// 11363B0 slot 8 -> 7425E0 -> 568580 -> slot 9 (740B20) -> 740310.
// The last function may reject an item or select an indirect argument slot.
// Equal high-level draw counts do not prove these inputs match between eyes.
namespace particleSubmitScan {
using Submit=void (*)(u8 *,u8 *,u8 *);
static Submit nativeSubmit=nullptr;
static std::atomic<u64> until{0};
static SRWLOCK lock=SRWLOCK_INIT;
static u64 seen=0,next=0;static unsigned pairs=0,counts[2]{};
static u32 frame=0;static bool pending=false;
static std::atomic<u64> gpuRequest{0};
struct Readback {ID3D12Resource *buffer=nullptr;u32 render=0,pair=0;u64 request=0;bool pending=false;};
static Readback gpu[2];
static void captureGpu(u8 *ctx,u8 *item,int eye){
    if(eye<0||eye>1||g_flatRender.load()||g_afw.load())return;
    AcquireSRWLockExclusive(&lock);
    for(int e=0;e<2;++e){auto &c=gpu[e];if(c.pending&&pub::gpuDone(c.render,0)>0){
        void *p=nullptr;D3D12_RANGE read{0,65536};const HRESULT hr=c.buffer->Map(0,&read,&p);
        if(SUCCEEDED(hr)&&p){wchar_t path[MAX_PATH];swprintf(path,MAX_PATH,L"%ls\\particle_args_%llu_%u_%d.bin",g_dir,(unsigned long long)c.request,c.pair,e);
            FILE *f=_wfopen(path,L"wb");if(f){const size_t n=fwrite(p,1,65536,f);fclose(f);logf("PARTICLE GPU: completed request %llu pair %u eye %d render %u bytes %llu",(unsigned long long)c.request,c.pair,e,c.render,(unsigned long long)n);}
            D3D12_RANGE written{0,0};c.buffer->Unmap(0,&written);
        }else logf("PARTICLE GPU: map failed; no valid capture");
        c.pending=false;
    }}
    static u64 seenRequest=0,deadline=0;static u32 pair=0;static unsigned armed=0;
    const u64 request=gpuRequest.load(),now=GetTickCount64();
    if(request!=seenRequest){seenRequest=request;if(!gpu[0].pending&&!gpu[1].pending){armed=request?3:0;deadline=now+30000;}}
    if(now>=deadline)armed=0;
    const u32 current=*(u32 *)(g_base+RVA_FRAMECTR);
    if((eye==0&&armed==3)||(eye==1&&armed==2&&current==pair)){
        // 50DCD0 binds this record into ctx+C80; 50DAA0 consumes record[0]
        // with byte offset slot*32 and transitions it to INDIRECT_ARGUMENT.
        u8 *record=*(u8 **)(g_base+GV_RVA(0x3487508));auto *gl=taa::listOf(ctx);
        bool valid=ctx&&readable(ctx,0xC88)&&record&&readable(record,40)&&*(u8 **)(ctx+0xC80)==record&&!*(u64 *)(record+0x20);
        ID3D12Resource *src=valid?*(ID3D12Resource **)record:nullptr;
        valid=valid&&src&&readable(src,8)&&gl;
        if(valid){const auto d=src->GetDesc();valid=d.Dimension==D3D12_RESOURCE_DIMENSION_BUFFER&&d.Width>=65536;}
        auto &c=gpu[eye];
        if(valid&&!c.buffer){ID3D12Device *dv=nullptr;valid=SUCCEEDED(src->GetDevice(IID_PPV_ARGS(&dv)))&&dv;
            if(valid){D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_READBACK;D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=65536;d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
                valid=SUCCEEDED(dv->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&c.buffer)));dv->Release();}}
        if(valid){auto transition=(void(*)(u8 *,u8 *,int))(g_base+GV_RVA(0x4FDB50));
            transition(ctx,record,D3D12_RESOURCE_STATE_COPY_SOURCE);((void(*)(u8 *))(g_base+RVA_CTX_FLUSHBARRIERS))(ctx);
            gl->CopyBufferRegion(c.buffer,0,src,0,65536);
            transition(ctx,record,D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);((void(*)(u8 *))(g_base+RVA_CTX_FLUSHBARRIERS))(ctx);
            if(eye==0)pair=current;c.pair=current;c.render=frameCtr();c.request=request;c.pending=true;armed&=~(1u<<eye);
            logf("PARTICLE GPU: queued request %llu pair %u eye %d render %u first item %p",(unsigned long long)request,current,eye,c.render,item);
        }else{armed=0;logf("PARTICLE GPU: unsupported native buffer; capture disabled");}
    }else if(eye==1&&armed==2&&current!=pair){armed=0;logf("PARTICLE GPU: pair changed; incomplete capture");}
    if(!armed&&!gpu[0].pending&&!gpu[1].pending){u64 expected=request;gpuRequest.compare_exchange_strong(expected,0);}
    ReleaseSRWLockExclusive(&lock);
}
static void hSubmit(u8 *renderer,u8 *item,u8 *ctx){
    const u64 end=until.load(std::memory_order_relaxed);
    if(!end&&!gpuRequest.load(std::memory_order_relaxed)){nativeSubmit(renderer,item,ctx);return;}
    const auto caller=(uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base;
    const unsigned path=caller==GV_RVA(0x740D42)?1:caller==GV_RVA(0x741026)?2:caller==GV_RVA(0x74135A)?3:0;
    const u64 now=GetTickCount64();const int eye=g_zPhase.load();
    if(end&&now<end&&eye>=0&&eye<2&&g_cfg.xr==4&&!g_afw.load()&&!g_flatRender.load()&&
       path){
        AcquireSRWLockExclusive(&lock);
        if(end!=seen){seen=end;next=0;pairs=0;pending=false;}
        const u32 current=*(const u32 *)(g_base+RVA_FRAMECTR);
        if(pending&&current!=frame){pending=false;++pairs;}
        if(!pending&&eye==0&&now>=next&&pairs<4){pending=true;frame=current;counts[0]=counts[1]=0;next=now+500;}
        if(pending&&current==frame&&counts[eye]<64&&renderer&&readable(renderer,0x1C4)&&item&&readable(item,0x158)){
            ++counts[eye];const u8 *state=*(u8 **)(item+0x110);const u32 index=*(u32 *)(item+0x140);
            const bool stateOk=state&&readable(state,8);const u32 alive=stateOk?*(const u32 *)(state+4):0;
            const int a=*(int *)(item+0x138),b=*(int *)(item+0x13C);
            const bool storage=*(u64 *)(item+0x128)!=0;
            const bool eligible=stateOk&&alive&&storage&&index<2&&(index?b:a)>=0;
            logf("PARTICLE SUBMIT pair %u frame %u eye %d pass %u renderer %p item %p alive %u storage %d index %u slots %d/%d eligible %d argument %d particle parity %u draw path %u",pairs,frame,eye,*(u32 *)(renderer+0x1C0),renderer,item,alive,storage,index,a,b,eligible,index<2?(index?a:b):-1,*(u32 *)(g_base+GV_RVA(0x3487450)),path);
        }
        ReleaseSRWLockExclusive(&lock);
    }
    nativeSubmit(renderer,item,ctx);
    if(gpuRequest.load()&&path)captureGpu(ctx,item,eye);
}
static void install(){
    const Sig s={"particle indirect submit",GV_RVA(0x740310),"40 53 55 57 48 83 EC 70 48 8B 05 ?? ?? ?? ?? 48 33 C4"};
    const Sig c={"particle submit caller",GV_RVA(0x740D3D),"E8 CE F5 FF FF"};
    const Sig d={"particle submit second caller",GV_RVA(0x741021),"E8 EA F2 FF FF"},e={"particle submit third caller",GV_RVA(0x741355),"E8 B6 EF FF FF"};
    const auto status=checkSig(s)&&checkSig(c)&&checkSig(d)&&checkSig(e)?MH_CreateHook(g_base+s.rva,(void *)hSubmit,(void **)&nativeSubmit):MH_ERROR_NOT_EXECUTABLE;
    logf("PARTICLE SUBMIT: read-only bounded probe %s",MH_StatusToString(status));
}
}
