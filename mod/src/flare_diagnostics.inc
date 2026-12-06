// Included only in the isolated profile, inside z0. A bounded, explicitly
// requested observers and default-off directional-query candidate. GPU captures
// temporarily transition and restore source buffers. No INI changes.
namespace flareDiagnostics {
using Evaluate = bool (*)(signed char, u8 *, float *, float *, float *);
using Submit = u64 (*)(u8 *, u8 *, u8 *, u8 *, u64);
static Evaluate evaluate = nullptr;
static Submit submit = nullptr;
static std::atomic<u64> nextEval[2][3]{}, nextSubmit[2]{};
static bool due(std::atomic<u64>& next) {
    const u64 now=GetTickCount64();
    if(now>=g_flareScanUntil.load())return false;
    u64 t=next.load();
    return now>=t && next.compare_exchange_strong(t,now+500);
}
static bool hEvaluate(signed char index,u8 *view,float *out,float *direction,float *size) {
    const int eye=g_zPhase.load();
    const bool result=evaluate(index,view,out,direction,size);
    if(eye>=0&&eye<2&&index>=0&&index<3&&!g_flatRender.load()&&due(nextEval[eye][(int)index])) {
        const u8 *cam=view&&readable(view,16)?*(u8 **)view:nullptr;
        logf("FLARE SCAN eval: frame %u eye %d index %d accepted %d flags %x camera %p intensity %.6f uv-size %.6f %.6f %.6f rgb %.6f %.6f %.6f direction %.6f %.6f %.6f",
            *(u32 *)(g_base+RVA_FRAMECTR),eye,(int)index,(int)result,
            view&&readable(view+8,4)?*(u32 *)(view+8):0,(const void *)cam,
            index<2?*(float *)(g_base+GV_RVA(0x348C7A8)+index*8):-1.0f,
            result&&out?out[0]:0,result&&out?out[1]:0,result&&out?out[2]:0,
            result&&out?out[3]:0,result&&out?out[4]:0,result&&out?out[5]:0,
            result&&direction?direction[0]:0,result&&direction?direction[1]:0,result&&direction?direction[2]:0);
    }
    return result;
}
// Buffers use *(handle), unlike render targets' *(handle+0x10).
// Verified 7E3D30 -> 4FDB50: record[0] is the D3D12 buffer, and the
// engine tracks its barriers separately from texture records.
struct QueryCapture { ID3D12Resource *raw=nullptr,*reduced=nullptr; u32 frame=0, pair=0; int count=0; bool pending=false; };
static QueryCapture queryCapture[2]; static SRWLOCK queryLock=SRWLOCK_INIT;
static void queryGpu(u8 *ctx,u8 *array,int eye) {
    if(eye<0||eye>1||g_flatRender.load()||g_afw.load())return;
    AcquireSRWLockExclusive(&queryLock);
    for(int e=0;e<2;++e){auto &c=queryCapture[e];
        if(c.pending && pub::gpuDone(c.frame,0)>0){
            void *raw=nullptr,*reduced=nullptr;D3D12_RANGE rr{0,256},fr{0,64};
            const HRESULT a=c.raw->Map(0,&rr,&raw), b=c.reduced->Map(0,&fr,&reduced);
            if(SUCCEEDED(a)&&SUCCEEDED(b)&&raw&&reduced){
                const u64 *q=(const u64 *)raw;const float *v=(const float *)reduced;
                logf("FLARE GPU: completed pair %u eye %d render %u count %d",c.pair,e,c.frame,c.count);
                for(int i=0;i<c.count;++i)logf("FLARE GPU item: pair %u eye %d item %d raw %llu / %llu reduced %.9g bits %08x",c.pair,e,i,(unsigned long long)q[2*i],(unsigned long long)q[2*i+1],v[i],((const u32 *)reduced)[i]);
            } else logf("FLARE GPU: map failed; no result");
            D3D12_RANGE written{0,0};if(SUCCEEDED(a))c.raw->Unmap(0,&written);if(SUCCEEDED(b))c.reduced->Unmap(0,&written);c.pending=false;
        }
    }
    static u64 seen=0,deadline=0;static unsigned armed=0;static u32 pair=0;
    const u64 req=g_flareReadbackRequest.load(),now=GetTickCount64();
    if(req!=seen){seen=req;if(!queryCapture[0].pending&&!queryCapture[1].pending){armed=req?3:0;deadline=now+30000;pair=0;}}
    if(now>=deadline)armed=0;
    auto &c=queryCapture[eye];
    if((armed&(1u<<eye)) && !c.pending && array && readable(array+8,4)){
        const u32 nativeFrame=*(const u32 *)(g_base+RVA_FRAMECTR);
        if(eye==0 && armed==3)pair=nativeFrame;
        if((eye==0 && armed==3)||(eye==1 && armed==2 && pair==nativeFrame)){
            const int count=std::max(0,std::min(16,*(int *)(array+8)));
            u8 *records[2]={*(u8 **)(g_base+GV_RVA(0x34B6430)),*(u8 **)(g_base+GV_RVA(0x34B6450))};
            ID3D12Resource *src[2]={};bool valid=count>0;
            for(int k=0;k<2&&valid;++k){valid=records[k]&&readable(records[k],40);if(valid){src[k]=*(ID3D12Resource **)records[k];valid=src[k]&&readable(src[k],8)&&!*(u64 *)(records[k]+0x20);if(valid){auto d=src[k]->GetDesc();valid=d.Dimension==D3D12_RESOURCE_DIMENSION_BUFFER&&d.Width>=(k?64u:256u);}}}
            auto *gl=taa::listOf(ctx);
            if(valid&&gl){
                ID3D12Device *dv=nullptr;valid=SUCCEEDED(src[0]->GetDevice(IID_PPV_ARGS(&dv)))&&dv;
                if(valid){for(int k=0;k<2&&valid;++k){ID3D12Resource *&dst=k?c.reduced:c.raw;if(!dst){D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_READBACK;D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=k?64:256;d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;valid=SUCCEEDED(dv->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&dst)));}}dv->Release();}
                if(valid){for(int k=0;k<2;++k){auto transition=(void(*)(u8 *,u8 *,int))(g_base+GV_RVA(0x4FDB50));transition(ctx,records[k],D3D12_RESOURCE_STATE_COPY_SOURCE);((void(*)(u8 *))(g_base+RVA_CTX_FLUSHBARRIERS))(ctx);gl->CopyBufferRegion(k?c.reduced:c.raw,0,src[k],0,k?64:256);transition(ctx,records[k],D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE|D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);((void(*)(u8 *))(g_base+RVA_CTX_FLUSHBARRIERS))(ctx);}c.frame=frameCtr();c.pair=nativeFrame;c.count=count;c.pending=true;armed&=~(1u<<eye);logf("FLARE GPU: queued pair %u eye %d render %u",nativeFrame,eye,c.frame);}
            }
            if(!valid){armed=0;logf("FLARE GPU: unsupported buffer layout; capture disabled");}
        }else if(eye==1&&armed==2){armed=0;logf("FLARE GPU: pair changed; incomplete capture");}
    }
    // Fixed small readback allocations remain alive until process teardown.
    // No timer or guessed frame age is used to read or recycle pending GPU data.
    ReleaseSRWLockExclusive(&queryLock);
}
static u64 hSubmit(u8 *self,u8 *ctx,u8 *cam,u8 *array,u64 extra) {
    const int eye=g_zPhase.load();
    queryGpu(ctx,array,eye);
    if(eye>=0&&eye<2&&!g_flatRender.load()&&array&&readable(array,16)&&due(nextSubmit[eye])) {
        const int count=*(int *)(array+8);const float *items=*(const float **)array;
        logf("FLARE SCAN submit: frame %u eye %d count %d camera %p query %p results %p reduced %p",
            *(u32 *)(g_base+RVA_FRAMECTR),eye,count,(void *)cam,
            *(void **)(g_base+GV_RVA(0x34B6428)),*(void **)(g_base+GV_RVA(0x34B6430)),*(void **)(g_base+GV_RVA(0x34B6450)));
        if(count>0&&count<=64&&items&&readable(items,(size_t)count*24))for(int i=0;i<count&&i<3;++i)
            logf("FLARE SCAN item: eye %d item %d uv-size %.6f %.6f %.6f rgb %.6f %.6f %.6f",eye,i,
                items[i*6],items[i*6+1],items[i*6+2],items[i*6+3],items[i*6+4],items[i*6+5]);
    }
    return submit(self,ctx,cam,array,extra);
}
static void install() {
    const Sig e={"celestial flare evaluation",GV_RVA(0x7E90A0),"48 8B C4 53 55 56 57 41 56 48 81 EC 70 01 00 00"};
    const Sig s={"flare sprite submission",GV_RVA(0x7E6340),"48 8B C4 53 57 48 81 EC A8 00 00 00"};
    const auto er=checkSig(e)?MH_CreateHook(g_base+e.rva,(void *)hEvaluate,(void **)&evaluate):MH_ERROR_NOT_EXECUTABLE;
    const auto sr=checkSig(s)?MH_CreateHook(g_base+s.rva,(void *)hSubmit,(void **)&submit):MH_ERROR_NOT_EXECUTABLE;
    logf("FLARE SCAN: evaluation %s submission %s; inactive until near.txt flarescan seconds (max 30)",MH_StatusToString(er),MH_StatusToString(sr));
}
}
