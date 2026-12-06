// Included inside cbt ONLY in the flat scripted-observer build. No INI writes,
// progress writes, shared asset edits, or direct action construction. One command
// requests one native Y press; only that request's heavy-start may change rate.
namespace native_charge_probe {
static SRWLOCK lock=SRWLOCK_INIT;
static bool (*fallback)(u8*)=nullptr;
static u8 *owner=nullptr,*model=nullptr;
static int modelOffset=0,modelOffset2=0;
static u64 start=0,issued=0,until=0,deadline=0;
static u32 duration=0,packet=0;
static float rate=1;
static bool pending=false,releaseSent=false,scaled=false;
struct InputRead {uintptr_t caller=0;u32 kind=0,key=0,count=0;bool result=false;float window=0;u64 first=0,last=0;};
static InputRead inputReads[256];static unsigned inputReadCount=0,inputReadDrops=0;
static void readAt(uintptr_t caller,unsigned kind,unsigned key,float window,bool result){
    const u64 now=GetTickCount64();
    if(!TryAcquireSRWLockExclusive(&lock))return;
    if(start&&now>=start&&now<deadline){
        unsigned i=0;for(;i<inputReadCount;++i){const auto &r=inputReads[i];
            if(r.caller==caller&&r.kind==kind&&r.key==key&&r.result==result&&r.window==window)break;}
        if(i<inputReadCount){++inputReads[i].count;inputReads[i].last=now-start;}
        else if(inputReadCount<256)inputReads[inputReadCount++]={caller,kind,key,1,result,window,now-start,now-start};
        else ++inputReadDrops;
    }
    ReleaseSRWLockExclusive(&lock);
}
using Pressed=bool(*)(void*,int,float);using Held=bool(*)(void*,int);using Info=u64(*)(void*,int);
static Pressed originalPressed=nullptr;static Held originalHeld=nullptr;
static Info originalInfo=nullptr,originalPeek=nullptr;
static bool pressed(void *context,int key,float window){const bool r=originalPressed(context,key,window);
    readAt((uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base,0,key,window,r);return r;}
static bool held(void *context,int key){const bool r=originalHeld(context,key);
    readAt((uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base,1,key,0,r);return r;}
static u64 info(void *context,int key){const u64 r=originalInfo(context,key);
    readAt((uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base,2,key,0,r!=0);return r;}
static u64 peek(void *context,int key){const u64 r=originalPeek(context,key);
    readAt((uintptr_t)__builtin_return_address(0)-(uintptr_t)g_base,3,key,0,r!=0);return r;}
static void install(){
    struct H {Sig sig;void *hook;void **original;};
    const H hooks[]={
      {{"charge button pressed clock",GV_RVA(0x536a50),"48 89 74 24 10 57 48 83 EC 30 48 8B F1 0F 29 74 24 20"},(void*)pressed,(void**)&originalPressed},
      {{"charge button held",GV_RVA(0x536890),"48 89 74 24 10 57 48 83 EC 20 48 8B F1"},(void*)held,(void**)&originalHeld},
      {{"charge button info",GV_RVA(0x53a520),"48 89 5C 24 18 48 89 74 24 20 57 48 83 EC 50"},(void*)info,(void**)&originalInfo},
      {{"charge button info peek",GV_RVA(0x53a660),"48 89 5C 24 18 48 89 74 24 20 57 48 83 EC 50"},(void*)peek,(void**)&originalPeek}};
    for(const auto &h:hooks){if(!checkSig(h.sig)){logf("CHARGE INPUT: %s signature refused",h.sig.name);continue;}
        logf("CHARGE INPUT: %s %s",h.sig.name,MH_StatusToString(MH_CreateHook(g_base+h.sig.rva,h.hook,h.original)));}
}
static bool allowed() {
    if(!g_playFlat||g_cfg.xr!=0||!owner||fp::heroPtr()!=owner)return false;
    int count=0;
    return fp::findModel(owner,modelOffset,modelOffset2,count)==model&&model&&count==634;
}
static void command(const char *value) {
    unsigned ms=0;float speed=0;
    if(sscanf(value,"%u,%f",&ms,&speed)!=2 || ms<20 || ms>700 ||
       !std::isfinite(speed) || speed<1 || speed>8 || !g_playFlat || g_cfg.xr!=0){
        logf("CHARGE PROBE: refused; expected hold-ms,rate (20..700,1..8), flat only");return;
    }
    AcquireSRWLockExclusive(&lock);
    if(pending || GetTickCount64()<deadline){ReleaseSRWLockExclusive(&lock);logf("CHARGE PROBE: busy");return;}
    owner=fp::heroPtr();int count=0;modelOffset=modelOffset2=0;
    model=owner?fp::findModel(owner,modelOffset,modelOffset2,count):nullptr;
    const int head=model?avatar_rig::knownHead((uintptr_t)model,count,
        [](uintptr_t p,void *d,size_t n){return gv_safe_copy(d,(const void*)p,n);}):-1;
    if(!allowed()||head!=78){ReleaseSRWLockExclusive(&lock);logf("CHARGE PROBE: refused; no native child rig");return;}
    duration=ms;rate=speed;pending=true;start=until=deadline=0;issued=GetTickCount64();
    releaseSent=scaled=false;
    ReleaseSRWLockExclusive(&lock);
    logf("CHARGE PROBE: queued %u ms Y, heavy-start rate %.2f",ms,speed);
}
static void poll() {
    // The general near.txt reader lives in a VR-only reporting path. This
    // distinct observer command is intentionally polled during flat gameplay.
    if(!g_playFlat||g_cfg.xr!=0)return;
    // Aggregate off the input/action thread. Observation never alters arguments,
    // button ages, shared input state, return values or native action selection.
    InputRead batch[256];unsigned n=0,lost=0;
    AcquireSRWLockExclusive(&lock);
    if(inputReadCount && (!deadline || GetTickCount64()>=deadline)){
        n=inputReadCount;memcpy(batch,inputReads,n*sizeof *batch);inputReadCount=0;
        lost=inputReadDrops;inputReadDrops=0;
    }
    ReleaseSRWLockExclusive(&lock);
    for(unsigned i=0;i<n;++i){const auto &r=batch[i];
        logf("CHARGE INPUT kind=%u key=%u caller=%llx result=%d window=%.6f calls=%u first=%llu last=%llu drops=%u",
            r.kind,r.key,(unsigned long long)r.caller,r.result,r.window,r.count,
            (unsigned long long)r.first,(unsigned long long)r.last,lost);}
    wchar_t path[MAX_PATH];swprintf(path,MAX_PATH,L"%ls\\training_charge_probe.txt",g_dir);
    FILE *f=_wfopen(path,L"r");if(!f)return;
    char value[32]{};const int scanned=fscanf(f,"%31s",value);fclose(f);
    if(_wremove(path)!=0){logf("CHARGE PROBE: cannot consume command; refused");return;}
    if(scanned==1)command(value);
}
static bool input(u8 *state) {
    const u64 now=GetTickCount64();bool owned=false,down=false;
    AcquireSRWLockExclusive(&lock);
    if(deadline&&now>=deadline){owned=start&&!releaseSent;releaseSent=true;deadline=0;start=0;}
    if((pending||deadline) && (!allowed() || (pending&&now-issued>2000))){
        if(pending)logf("CHARGE PROBE: queued command expired or lost its child actor before input; no attack requested");
        owned=!releaseSent&&start;pending=false;deadline=start=until=0;releaseSent=true;
    }else{
        if(pending){pending=false;start=now;until=now+duration;deadline=now+2000;
            logf("CHARGE PROBE: Y down at %llu (%u ms, rate %.2f)",(unsigned long long)now,duration,rate);}
        if(start && now<until){owned=true;down=true;}
        else if(start&&!releaseSent){owned=true;releaseSent=true;
            logf("CHARGE PROBE: Y up after %llu ms",(unsigned long long)(now-start));}
    }
    if(owned){memset(state,0,16);*(u32*)state=++packet;if(down)*(uint16_t*)(state+4)=vrin::XB_Y;}
    ReleaseSRWLockExclusive(&lock);
    return owned || (fallback&&fallback(state));
}
static void launched(u8 *action) {
    if(!action||!readable(action,0x140))return;
    const u64 now=GetTickCount64();float requested=1;bool change=false;
    u8 *definition=*(u8**)(action+0x28);
    if(!definition||!readable(definition+0x18,8))return;
    const u64 id=*(u64*)(definition+0x18);
    AcquireSRWLockExclusive(&lock);
    if(!start||now>=deadline||*(u8**)(action+0x38)!=owner||!allowed()){ReleaseSRWLockExclusive(&lock);return;}
    if(id==training_thrust::Tap::startAction || id==0x9600081c23bec5caULL || id==training_thrust::piercingAction)
        logf("CHARGE PROBE: launch %016llx after %llu ms (hold %u, rate %.2f)",
            (unsigned long long)id,(unsigned long long)(now-start),duration,rate);
    if(id==training_thrust::Tap::startAction&&!scaled){scaled=true;requested=rate;change=true;}
    ReleaseSRWLockExclusive(&lock);
    if(!change || requested==1)return;
    static const u8 signature[]={0x0f,0x57,0xc0,0x0f,0x2f,0xc8,0x73,0x08,0xf3,0x0f,0x10,0x0d,game_layout::guardByte(0x80, 0x90),game_layout::guardByte(0xdf, 0x24),game_layout::guardByte(0x9a, 0x9c),0x00};
    if(!g_base||memcmp(g_base+GV_RVA(0x9ee6e0),signature,sizeof signature) ||
       *(u8**)action!=g_base+GV_RVA(0x1215428) || rdF(action+0x138)!=1.f){
        logf("CHARGE PROBE: rate setter/layout refused; native rate unchanged");return;
    }
    ((void(*)(u8*,float))(g_base+GV_RVA(0x9ee6e0)))(action,requested);
    logf("CHARGE PROBE: own heavy-start rate applied %.2f",rdF(action+0x138));
}
}
