// Included inside taa, isolated profile only. One-shot arming file; no INI edits.
// Fog copies use the native DIRECT list and restore its documented SRV state.
// Disk writes start only after pub's SAME-QUEUE submission fence has retired.
namespace haze {
static constexpr u64 budget=1024ull*1024*1024, imageLimit=64ull*1024*1024;
struct Job {
    std::atomic<int> state{0}; // 0 free, 1 recorded, 2 fenced, 3 writing, 4 retained after failure
    haze_readback::Image image[15];
    u8 camera[CAMSZ]{},root[0xCD0]{},general[0x390]{},composite[0x158]{};
    u32 frame=0,renderFrame=0,number=0;int eye=0;bool manual=false,generalValid=false,color=false;
    bool compositeValid=false;
    u64 at=0,value=0;ID3D12Fence *fence=nullptr;
};
static Job jobs[2];static std::atomic<bool> enabled{false},request{false};
static wchar_t directory[MAX_PATH]{};static bool checked=false;
static u64 used=0,nextAuto=0,startAt=0,lastManual=0;static unsigned autoCount=0,manualCount=0,sequence=0;
static u32 selected=0;static bool selectedManual=false;static u64 selectedAt=0;static unsigned taken=0;
static bool manualOnly=false;
static int stageIndex(int pass){
    switch(pass){case 36:return 4;case 38:return 5;case 45:return 6;
        case 50:return 7;case 52:return 8;case 53:return 9;case 57:return 10;
        case 30:return 11;case 32:return 12;
        case 560:return 13;case 561:return 14;default:return -1;}
}
static bool wantsStage(int eye,u32 frame,int pass){
    const int i=stageIndex(pass);if(i<0||eye<0||eye>1)return false;
    auto &j=jobs[eye];return j.state.load()==1&&j.renderFrame==frame&&!j.image[i].buffer;
}
static void blob(const wchar_t *base,const wchar_t *suffix,const void *p,size_t size) {
    wchar_t path[MAX_PATH];swprintf(path,MAX_PATH,L"%ls-%ls",base,suffix);
    if(FILE *f=_wfopen(path,L"wb")){fwrite(p,1,size,f);fclose(f);}
}
static DWORD WINAPI writer(void *) {
    for(;;){
        for(auto &j:jobs){
            if(j.state.load(std::memory_order_acquire)!=2||!haze_readback::retired(j.fence,j.value))continue;
            j.state=3;
            wchar_t base[MAX_PATH],path[MAX_PATH];
            swprintf(base,MAX_PATH,L"%ls\\pair%02u-%ls-frame%u",directory,j.number,j.eye?L"R":L"L",j.frame);
            blob(base,L"camera.bin",j.camera,sizeof j.camera);blob(base,L"fog-root.bin",j.root,sizeof j.root);
            if(j.generalValid)blob(base,L"general.bin",j.general,sizeof j.general);
            if(j.compositeValid)blob(base,L"composite.bin",j.composite,sizeof j.composite);
            swprintf(path,MAX_PATH,L"%ls.json",base);FILE *f=_wfopen(path,L"wb");
            if(f)fprintf(f,"{\"frame\":%u,\"eye\":%d,\"pair\":%u,\"marked\":%s,\"tick_ms\":%llu,\"general_valid\":%s,\"color_matched\":%s,\"images\":[",j.frame,j.eye,j.number,j.manual?"true":"false",(unsigned long long)j.at,j.generalValid?"true":"false",j.color?"true":"false");
            const wchar_t *names[]={L"fog-final",L"fog-companion",L"color",L"depth-guide",L"before-body36",L"before-body38",L"before-body45",L"before-body50",L"before-body52",L"before-body53",L"before-body57",L"before-body30",L"before-body32",L"before-pre56",L"after-pre56"};bool comma=false,ok=f!=nullptr;
            static_assert(sizeof(names)/sizeof(names[0])==sizeof(j.image)/sizeof(j.image[0]),"capture names must cover every image");
            for(int i=0;i<15;++i)if(j.image[i].buffer){auto &im=j.image[i];
                swprintf(path,MAX_PATH,L"%ls-%ls.raw",base,names[i]);const bool saved=im.write(path);ok=ok&&saved;
                if(f)fprintf(f,"%s{\"kind\":%d,\"saved\":%s,\"format\":%u,\"width\":%u,\"height\":%u,\"depth\":%u,\"row_pitch\":%u,\"rows\":%u,\"row_bytes\":%llu,\"bytes\":%llu}",comma?",":"",i,saved?"true":"false",unsigned(im.footprint.Footprint.Format),im.footprint.Footprint.Width,im.footprint.Footprint.Height,im.footprint.Footprint.Depth,im.footprint.Footprint.RowPitch,im.rows,(unsigned long long)im.rowBytes,(unsigned long long)im.bytes);
                comma=true;im.release();
            }
            if(f){fprintf(f,"]}\n");ok=(fclose(f)==0)&&ok;}
            logf("HAZE GPU: pair %u eye %d frame %u saved %d color matched %d",j.number,j.eye,j.frame,ok,j.color);
            j.fence->Release();j.fence=nullptr;j.state.store(0,std::memory_order_release);
        }
        Sleep(20);
    }
}
static void initialize(){
    if(checked)return;checked=true;
    wchar_t arm[MAX_PATH];swprintf(arm,MAX_PATH,L"%ls\\haze_capture.arm",g_dir);
    if(GetFileAttributesW(arm)==INVALID_FILE_ATTRIBUTES)return;
    if(FILE *f=_wfopen(arm,L"rb")){char mode[256]{};fread(mode,1,sizeof(mode)-1,f);fclose(f);manualOnly=strstr(mode,"manual-only")!=nullptr;}
    wchar_t parent[MAX_PATH];swprintf(parent,MAX_PATH,L"%ls\\haze-captures",g_dir);CreateDirectoryW(parent,nullptr);
    SYSTEMTIME t{};GetLocalTime(&t);
    swprintf(directory,MAX_PATH,L"%ls\\%04u%02u%02u-%02u%02u%02u-%lu",parent,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,(unsigned long)GetCurrentProcessId());
    if(!CreateDirectoryW(directory,nullptr))return;
    wchar_t consumed[MAX_PATH];swprintf(consumed,MAX_PATH,L"%ls\\request.txt",directory);
    if(!MoveFileW(arm,consumed))return;
    HANDLE h=CreateThread(nullptr,0,writer,nullptr,0,nullptr);
    if(!h){MoveFileW(consumed,arm);logf("HAZE GPU: worker unavailable; not armed");return;}
    CloseHandle(h);enabled=true;
    logf("HAZE GPU: armed - %u automatic cutscene pairs, up to 8 Numpad 9 marked pairs subject to 1 GiB maximum; %ls",manualOnly?0u:12u,directory);
}
static void hotkey(){
    static bool prior=false;
    const bool down=(GetAsyncKeyState(VK_NUMPAD9)&0x8000)&&!(GetAsyncKeyState(VK_CONTROL)&0x8000)&&!(GetAsyncKeyState(VK_SHIFT)&0x8000)&&!(GetAsyncKeyState(VK_MENU)&0x8000);
    if(down&&!prior&&enabled.load()){request=true;logf("HAZE GPU: bad/good moment marked; next native pair requested");}prior=down;
}
static bool begin(int eye){
    initialize();if(!enabled.load()||eye<0||eye>1||g_cfg.xr!=4||!sfActive()||g_afw.load()||g_flatRender.load())return false;
    const u32 frame=*(u32 *)(g_base+RVA_FRAMECTR);const u64 now=GetTickCount64();
    if(eye==0&&jobs[0].state.load()==0&&jobs[1].state.load()==0&&used<budget){
        const bool mark=request.load()&&manualCount<8&&now-lastManual>=1000;
        const bool automatic=!manualOnly&&(g_cineCur.load()||g_sceneBarsPub.load())&&autoCount<12&&now>=nextAuto&&(!startAt||now-startAt<300000);
        if(mark||automatic){
            if(mark){request=false;++manualCount;lastManual=now;}else{++autoCount;nextAuto=now+20000;if(!startAt)startAt=now;}
            selected=frame;selectedAt=now;selectedManual=mark;taken=0;++sequence;
        }
    }
    return selected&&frame==selected&&now-selectedAt<1000&&!(taken&(1u<<eye))&&jobs[eye].state.load()==0;
}
static void fog(int eye,u8 *cam,u8 *ctx,const u8 *root){
    if(!selected||eye<0||eye>1||jobs[eye].state.load()!=0||!cam||!root||!readable(root,0xCD0))return;
    taken|=1u<<eye;auto *gl=listOf(ctx);
    if(!gl||gl->GetType()!=D3D12_COMMAND_LIST_TYPE_DIRECT||*(u8 *)(g_base+GV_RVA(0x1CC1029))){
        logf("HAZE GPU: frame %u eye %d skipped: no verified direct fog queue",selected,eye);return;
    }
    Job &j=jobs[eye];u8 *handle[2]={g_base+GV_RVA(0x33852B0),g_base+GV_RVA(0x33852D0)};ID3D12Resource *src[2]{};
    u64 reserve=0;bool ok=true;
    for(int i=0;i<2;++i){src[i]=nativeOf(handle[i]);u8 *rec=resOf(handle[i]);
        // A texture record's +20 is an object pointer (nativeRec), NOT the
        // buffer-record queue tag used by the separate particle-light path.
        if(!src[i]||!rec||src[i]->GetDesc().Dimension!=D3D12_RESOURCE_DIMENSION_TEXTURE3D||!j.image[i].prepare(src[i],imageLimit)){ok=false;break;}
        reserve+=j.image[i].bytes;
    }
    if(!ok||used+reserve+imageLimit>budget){for(auto &im:j.image)im.release();logf("HAZE GPU: resource/size gate refused frame %u eye %d",selected,eye);return;}
    used+=reserve;j.frame=selected;j.renderFrame=frameCtr();j.number=sequence;j.eye=eye;j.manual=selectedManual;j.at=GetTickCount64();j.color=false;j.compositeValid=false;
    memcpy(j.camera,cam,CAMSZ);memcpy(j.root,root,sizeof j.root);
    const u8 *general=*(u8 **)(g_base+GV_RVA(0x1EBCCE0));j.generalValid=general&&readable(general,sizeof j.general);if(j.generalValid)memcpy(j.general,general,sizeof j.general);
    for(int i=0;i<2;++i){engTrans(ctx,handle[i],D3D12_RESOURCE_STATE_COPY_SOURCE);j.image[i].record(gl,src[i]);engTrans(ctx,handle[i],D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE|D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);}
    j.state.store(1,std::memory_order_release);
}
static void color(ID3D12GraphicsCommandList *list,ID3D12Resource *source,int eye,u32 frame){
    if(eye<0||eye>1)return;auto &j=jobs[eye];
    if(j.state.load()!=1||j.renderFrame!=frame||j.color)return;
    if(j.image[2].prepare(source,imageLimit)&&used+j.image[2].bytes<=budget){used+=j.image[2].bytes;j.image[2].record(list,source);j.color=true;}
    else j.image[2].release();
}
static void composite(int eye,u32 frame,const u8 *block){
    if(eye<0||eye>1)return;
    auto &j=jobs[eye];if(j.state.load()!=1||j.renderFrame!=frame)return;
    if(!block||!readable(block,0x158))return;
    memcpy(j.composite,block,sizeof j.composite);j.compositeValid=true;
}
static void depth(ID3D12GraphicsCommandList *list,ID3D12Resource *source,int eye,u32 frame){
    if(eye<0||eye>1)return;auto &j=jobs[eye];
    if(j.state.load()!=1||j.renderFrame!=frame||j.image[3].buffer)return;
    // This is the existing transport depth guide, in its existing COPY_SOURCE
    // interval. It can include transparency processing; not a raw scene DSV.
    if(j.image[3].prepare(source,imageLimit)&&used+j.image[3].bytes<=budget){
        used+=j.image[3].bytes;j.image[3].record(list,source);
    }else j.image[3].release();
}
static void stage(u8 *ctx,u8 *handle,ID3D12Resource *source,int eye,u32 frame,int pass){
    if(!wantsStage(eye,frame,pass))return;
    auto *list=listOf(ctx);if(!list||list->GetType()!=D3D12_COMMAND_LIST_TYPE_DIRECT)return;
    // Reuse the existing transparency capture's native HDR target and exact
    // transition convention. Caller verifies resource identity and owner thread.
    if(!handle||!source||nativeOf(handle)!=source)return;
    auto &im=jobs[eye].image[stageIndex(pass)];
    if(!im.prepare(source,imageLimit)||used+im.bytes>budget){im.release();return;}
    used+=im.bytes;engTrans(ctx,handle,D3D12_RESOURCE_STATE_COPY_SOURCE);
    im.record(list,source);engTrans(ctx,handle,D3D12_RESOURCE_STATE_RENDER_TARGET);
}
static void submitted(ID3D12Fence *fence,u64 value,int eye,u32 renderFrame){
    if(!fence||!value||eye<0||eye>1)return;
    // Publication can lag native recording. Never retire the other eye's job
    // on this eye's fence, or compare against the engine's mutable current tick.
    auto &j=jobs[eye];
    if(j.state.load()==1&&j.renderFrame==renderFrame){fence->AddRef();j.fence=fence;j.value=value;j.state.store(2,std::memory_order_release);}
}
}
