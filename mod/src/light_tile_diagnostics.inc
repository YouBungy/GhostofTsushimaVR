// Scoped main-view light-plane correction and read-only VC diagnostics. "LIGHT TILES"
// is the historical log label, NOT a verified classification as local lamps.
// Archived 0x218-stride consumers include projected material/normal-map data;
// full-record hashes include unused fields. Neither equal counts nor unequal
// raw hashes establish light-source visibility. Identify the active consumer
// and relevant fields before using this probe to support a lighting change.
// The offsets below are
// verified against 77F340: lights +3C0/count +3C8, tile grid +358 (stride 204),
// dimensions +350/+354, references +370, output constants +1B0 and slots +1B8.
namespace lightTileScan {
// Actual SLightParams producer: 57F6A0 writes the plane descriptors at
// +48/+58 consumed by tiled-light shader 14a916b24c29. This is separate
// from the historical VC census below. Only its nested plane builder is repaired.
using LightParams = u8 *(*)(u8 *,u8 *);
static LightParams nativeParams=nullptr;
static std::atomic<int> repairPlanes{1};
static thread_local u8 *planeCamera=nullptr;
using PlaneGrid=void (*)(u8 *,const int *,int,int *,int,float *,int,float *,int *,int *);
static PlaneGrid nativePlanes=nullptr;
static void hPlaneGrid(u8 *cam,const int *viewport,int tile,int *rect,
                      int xc,float *x,int yc,float *y,int *nx,int *ny) {
    const bool owned=planeCamera && planeCamera==cam && repairPlanes.load() && tile==16;
    // The light producer omits both optional count outputs. Ask the native
    // builder for its actual counts before replacing either mapped plane array.
    int nativeX=0,nativeY=0;
    if(owned) {
        if(!nx) nx=&nativeX;
        if(!ny) ny=&nativeY;
    }
    nativePlanes(cam,viewport,tile,rect,xc,x,yc,y,nx,ny);
    if(!owned||!readable(cam,0x6B4)||!viewport||!readable(viewport,16)||!rect||!readable(rect,16)||!x||!y) return;
    const int64_t width=int64_t(rect[2])-rect[0],height=int64_t(rect[3])-rect[1];
    if(width<=0||height<=0||width>8192||height>8192) return;
    const int tx=int((width+15)/16),ty=int((height+15)/16);
    if(!readable(nx,sizeof(int))||!readable(ny,sizeof(int))||*nx!=tx||*ny!=ty||
       xc<=tx||yc<=ty||!readable(x,size_t(tx+1)*16)||!readable(y,size_t(ty+1)*16)) return;
    const bool fixed=light_tile_planes::grid((const float *)(cam+0x430),viewport,rect,tx,ty,xc,x,yc,y);
    static std::atomic<unsigned> samples{0};
    if(samples.load(std::memory_order_relaxed)<4 && samples.fetch_add(1,std::memory_order_relaxed)<4)
        logf("LIGHT PLANES: eye %d tiles %d/%d applied %d",g_camEye.load(),tx,ty,fixed);
}
#ifdef GOTVR_ISOLATED_VR_TEST
static std::atomic<u64> paramsUntil{0};
static u64 paramsSeen=0,paramsNext=0;static unsigned paramsPairs=0;
static u32 paramsFrame=0;static u8 *paramsLeft=nullptr;
static u8 paramsSaved[0x138]{};static bool paramsPending=false;
// The producer's second argument is a native resource-access packet, NOT a
// graphics context. Observe the actual consumer separately before attempting
// any GPU copy: the engine can dispatch this work on its async compute path.
using LightDispatch=void (*)(u8 *,u8 *,u8 *);
static LightDispatch nativeDispatch=nullptr;
static u64 dispatchSeen=0;static unsigned dispatchSamples=0;
static void hLightDispatch(u8 *owner,u8 *cam,u8 *ctx) {
    // Capture the actual consumer in the owner's next normal gameplay run.
    // Bounded, read-only and isolated-profile only: no simulator, GPU readback,
    // permanent logging or manual diagnostic hotkey needed.
    static std::atomic<bool> automatic{false};
    if(g_cfg.xr==4 && g_zPhase.load()==0 && !g_afw.load() && !g_flatRender.load() &&
       !automatic.exchange(true) && !paramsUntil.load()) {
        paramsUntil=GetTickCount64()+10000;
        logf("LIGHT DISPATCH: automatic first native-pair census (16 calls / 8 parameter pairs maximum)");
    }
    const u64 end=paramsUntil.load();
    const bool inspect=end&&GetTickCount64()<end&&g_cfg.xr==4&&!g_afw.load()&&!g_flatRender.load();
    if(inspect&&dispatchSeen!=end){dispatchSeen=end;dispatchSamples=0;}
    const bool sample=inspect&&dispatchSamples<16&&owner&&readable(owner,0x288)&&ctx&&readable(ctx,0x2A10);
    const u8 *before=sample?*(u8 **)(owner+0x280):nullptr;
    nativeDispatch(owner,cam,ctx);
    if(!sample)return;
    ++dispatchSamples;
    auto *gl=taa::listOf(ctx);
    const u8 *block=*(u8 **)(owner+0x280);
    const u8 *general=*(u8 **)(g_base+GV_RVA(0x1EBCCE0));
    logf("LIGHT DISPATCH frame %u eye %d owner %p cam %p ctx %p list %p type %d async %u ctxMode %u params before %p after %p general %p",
         *(u32 *)(g_base+RVA_FRAMECTR),g_zPhase.load(),owner,cam,ctx,gl,gl?(int)gl->GetType():-1,
         *(u8 *)(g_base+GV_RVA(0x1CC1029)),*(u32 *)(ctx+0x2A0C),before,block,general);
}
#endif
static u8 *hLightParams(u8 *cam,u8 *ctx) {
    u8 *out;
    { struct Scope { u8 *old; explicit Scope(u8 *c):old(planeCamera){planeCamera=c;} ~Scope(){planeCamera=old;} } scope(
        light_tile_planes::sourceView(g_cfg.xr,g_flatRender.load(),cam && cam==*(u8 **)(g_base+RVA_CAMA),
                                      g_zPhase.load(),g_camEye.load())?cam:nullptr);
      out=nativeParams(cam,ctx); }
#ifdef GOTVR_ISOLATED_VR_TEST
    const u64 end=paramsUntil.load(),now=GetTickCount64();
    if(end!=paramsSeen){paramsSeen=end;paramsNext=0;paramsPairs=0;paramsPending=false;}
    const int eye=g_zPhase.load();
    if(!end||now>=end||paramsPairs>=8||g_cfg.xr!=4||g_afw.load()||g_flatRender.load()||eye<0||eye>1)return out;
    const u32 frame=*(const u32 *)(g_base+RVA_FRAMECTR);
    if(eye==0){if(now<paramsNext)return out;paramsNext=now+500;paramsPending=false;}
    else if(!paramsPending||frame!=paramsFrame)return out;
    if(!cam||!readable(cam,0x6B4)||!out||!readable(out,0x138))return out;
    // SetViewProjFrustum inverts +430 into +4B0. Report the residual rather
    // than assuming an inverse is stale merely because the eyes differ.
    float vp[16],inv[16];memcpy(vp,cam+0x430,64);memcpy(inv,cam+0x4B0,64);
    double error=0;bool finite=true;
    for(int r=0;r<4;++r)for(int c=0;c<4;++c){double v=0;
        for(int k=0;k<4;++k)v+=(double)vp[r*4+k]*inv[k*4+c];
        finite=finite&&std::isfinite(v);error=std::max(error,std::abs(v-(r==c?1.0:0.0)));}
    const auto word=[&](unsigned o){u32 v;memcpy(&v,out+o,4);return v;};
    logf("LIGHT PARAMS pair %u frame %u eye %d cam %p block %p inverse finite %d residual %.8g general %u planes %u/%u records %u/%u list %u/%u",paramsPairs,frame,eye,cam,out,finite,error,word(0),word(0x48),word(0x58),word(0x70),word(0x74),word(0x78),word(0x88));
    if(eye==0){paramsFrame=frame;paramsLeft=out;memcpy(paramsSaved,out,sizeof paramsSaved);paramsPending=true;}
    else {
        // Compare only fields written by this producer. Padding is undefined.
        const unsigned offsets[]={0,0x48,0x58,0x70,0x74,0x78,0x88,0x98,0xA8,0xB8,0xC8,0xD8,0xE8,0xF8,0x108,0x118,0x128};
        const bool available=paramsLeft&&readable(paramsLeft,sizeof paramsSaved);unsigned changed=0;
        if(available)for(unsigned o:offsets)changed+=memcmp(paramsLeft+o,paramsSaved+o,4)!=0;
        logf("LIGHT PARAMS ownership pair %u: distinct %d left readable %d overwritten fields %u",paramsPairs,out!=paramsLeft,available,changed);
        paramsPending=false;++paramsPairs;
    }
#endif
    return out;
}
static void installParams(){
    const Sig s={"tiled light parameter producer",GV_RVA(0x57F6A0),"48 8B C4 48 89 58 18 48 89 68 20 56 57 41 54 41 56 41 57 48 81 EC 40 01 00 00"};
    const auto status=checkSig(s)?MH_CreateHook(g_base+s.rva,(void *)hLightParams,(void **)&nativeParams):MH_ERROR_NOT_EXECUTABLE;
    logf("LIGHT PARAMS: scoped producer hook %s",MH_StatusToString(status));
    const Sig planes={"tiled light plane builder",GV_RVA(0x57FCD0),"4C 8B DC 56 57 41 54 48 81 EC 00 01 00 00"};
    const auto planeStatus=status==MH_OK&&checkSig(planes)?MH_CreateHook(g_base+planes.rva,(void *)hPlaneGrid,(void **)&nativePlanes):MH_ERROR_NOT_EXECUTABLE;
    logf("LIGHT PLANES: scoped VR source-eye correction %s",MH_StatusToString(planeStatus));
#ifdef GOTVR_ISOLATED_VR_TEST
    const Sig dispatch={"tiled light dispatch",GV_RVA(0x580460),"40 53 55 56 57 41 54 41 56 41 57 48 81 EC 80 00 00 00"};
    const auto dispatchStatus=checkSig(dispatch)?MH_CreateHook(g_base+dispatch.rva,(void *)hLightDispatch,(void **)&nativeDispatch):MH_ERROR_NOT_EXECUTABLE;
    logf("LIGHT DISPATCH: bounded consumer/queue probe %s",MH_StatusToString(dispatchStatus));
#endif
}
#ifdef GOTVR_ISOLATED_VR_TEST
static std::atomic<u64> until{0};
static u64 seen=0,next=0;static unsigned pairs=0;static u32 leftFrame=0;
static bool pending=false;static u8 *leftBlock=nullptr;static u32 leftDesc[9]{};
static u64 leftLights=0,leftTiles=0;
alignas(16) static u8 leftRecords[256*0x218]{};
static u32 leftRecordCount=0;
static u64 hashBytes(u64 h,const void *p,size_t n) {
    const auto *b=(const u8 *)p;
    for(size_t i=0;i<n;++i){h^=b[i];h*=1099511628211ull;}
    return h;
}
static bool descriptors(const u8 *p,u32 (&d)[9]) {
    if(!p||!readable(p,0x84))return false;
    d[0]=*(const u32 *)p;
    for(int i=0;i<4;++i){d[1+i]=*(const u32 *)(p+0x10+i*16);d[5+i]=*(const u32 *)(p+0x50+i*16);}
    return true;
}
struct Scope {
    bool active=false;int phase=-1;u32 frame=0;u8 *block=nullptr;u64 slots[4]{};
    u32 lights=0,refs=0,tiles=0,occupied=0,maxCount=0;u64 members=0;
    u64 lightHash=0,tileHash=0;bool lightReadable=false,tileReadable=false;
    explicit Scope(u8 *vc) {
        const u64 end=until.load(),now=GetTickCount64();
        if(end!=seen){seen=end;next=0;pairs=0;pending=false;leftBlock=nullptr;}
        phase=g_zPhase.load();
        if(!end||now>=end||pairs>=8||g_cfg.xr!=4||g_afw.load()||g_flatRender.load()||vc!=g_base+RVA_VIEWCONST||!readable(vc,0x3D0))return;
        frame=*(const u32 *)(g_base+RVA_FRAMECTR);
        if(phase==0){if(now<next)return;next=now+500;pending=true;leftFrame=frame;}
        else if(phase!=1||!pending)return;
        if(phase==1&&frame!=leftFrame){pending=false;++pairs;return;}
        block=*(u8 **)(vc+0x1B0);memcpy(slots,vc+0x1B8,sizeof slots);
        lights=*(u32 *)(vc+0x3C8);refs=*(u32 *)(vc+0x370);
        // 77F46C/77F484 copy exactly count*0x218 bytes from this array.
        // Equal counts alone do not establish equal light identities/data.
        const u8 *records=*(const u8 **)(vc+0x3C0);
        lightReadable=lights<=256&&(!lights||(records&&readable(records,(size_t)lights*0x218)));
        if(lightReadable)lightHash=hashBytes(1469598103934665603ull,records,(size_t)lights*0x218);
        if(phase==0){leftRecordCount=lightReadable?lights:0;if(leftRecordCount)memcpy(leftRecords,records,(size_t)lights*0x218);}
        else if(lightReadable&&lights&&lights==leftRecordCount){
            unsigned changed=0;char detail[1700]{};int used=0;
            for(size_t off=0;off<(size_t)lights*0x218;off+=4){
                u32 a,b;memcpy(&a,leftRecords+off,4);memcpy(&b,records+off,4);if(a==b)continue;
                ++changed;if(changed<=16){float af,bf;memcpy(&af,&a,4);memcpy(&bf,&b,4);
                    used+=snprintf(detail+used,sizeof(detail)-(size_t)used," | light%u+%03x %08x/%08x (%.6g/%.6g)",(unsigned)(off/0x218),(unsigned)(off%0x218),a,b,af,bf);}
            }
            logf("LIGHT RECORD DIFF pair %u: %u changed words%s",pairs,changed,detail);
        }
        const u32 w=*(u32 *)(vc+0x350),h=*(u32 *)(vc+0x354);const u8 *grid=*(const u8 **)(vc+0x358);
        if(w&&h&&w<=512&&h<=512&&(u64)w*h<=65536&&grid&&readable(grid,(size_t)w*h*0x204)) {
            tiles=w*h;
            tileReadable=true;tileHash=1469598103934665603ull;
            tileHash=hashBytes(tileHash,&w,sizeof w);tileHash=hashBytes(tileHash,&h,sizeof h);
            for(u32 i=0;i<tiles;++i){const u8 *t=grid+(size_t)i*0x204;const u32 n=*(const u32 *)(t+4);
                if(n>127){tileReadable=false;maxCount=std::max(maxCount,n);continue;}
                occupied+=n!=0;members+=n;maxCount=std::max(maxCount,n);
                // 77F5CE sorts active indices at +8. Canonicalize a private
                // copy; scheduling order and unused capacity are not evidence
                // of different light membership. Never mutate the native list.
                u32 indices[127];memcpy(indices,t+8,(size_t)n*4);std::sort(indices,indices+n);
                tileHash=hashBytes(tileHash,t,8);tileHash=hashBytes(tileHash,indices,(size_t)n*4);
            }
        }
        active=true;
    }
    ~Scope(){
        if(!active)return;
        u32 d[9]{},counts[4]{};const bool valid=descriptors(block,d);
        for(int i=0;i<4;++i)if(slots[i]&&readable((void *)slots[i],4))counts[i]=*(u32 *)slots[i];
        logf("LIGHT TILES pair %u frame %u eye %d: lights %u refs %u tiles %u occupied %u members %llu max %u block %p valid %d desc %u %u %u %u %u %u %u %u %u counts %u %u %u %u",pairs,frame,phase,lights,refs,tiles,occupied,(unsigned long long)members,maxCount,(void *)block,valid,d[0],d[1],d[2],d[3],d[4],d[5],d[6],d[7],d[8],counts[0],counts[1],counts[2],counts[3]);
        logf("LIGHT TILES content pair %u eye %d: records readable %d hash %016llx tiles readable %d hash %016llx",pairs,phase,lightReadable,(unsigned long long)lightHash,tileReadable,(unsigned long long)tileHash);
        if(phase==0){leftBlock=valid?block:nullptr;memcpy(leftDesc,d,sizeof d);leftLights=lightReadable?lightHash:0;leftTiles=tileReadable?tileHash:0;}
        else {u32 old[9]{};const bool available=descriptors(leftBlock,old);logf("LIGHT TILES pair %u: distinct blocks %d left descriptor available %d unchanged %d",pairs,block!=leftBlock,available,available&&!memcmp(old,leftDesc,sizeof old));pending=false;++pairs;}
        if(phase==1)logf("LIGHT TILES content comparison: records equal %d memberships equal %d (different native views may legitimately differ)",lightReadable&&leftLights&&leftLights==lightHash,tileReadable&&leftTiles&&leftTiles==tileHash);
    }
};
#endif
}
