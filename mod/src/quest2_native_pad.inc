// Included in vrin after padImpl. Ghost can prefer another connected native
// controller and return from its XInput poll before our DLL ever sees a read.
namespace touchConsumer {
using namespace native_touch_pad;
using Poll=bool (*)(u8 *);
using GetState=DWORD (WINAPI *)(DWORD,XS *);
static Poll original=nullptr;
static Native api{};
static Fresh freshness;
static GetState classified=nullptr;
static bool bypassesProxy=false, supplied=false, wasSuppressed=false;
static XS lastVr{};
static bool haveLastVr=false;
static unsigned reported=0;

// At this verified branch RDI is the device, DL is the original decision,
// and R8B is the connected result at the existing accept continuation.
extern "C" {
alignas(8) __attribute__((used)) static u8 *volatile gotvrTouchOwnedDevice asm("gotvrTouchOwnedDevice")=nullptr;
__attribute__((used)) static void *gotvrTouchFilterOriginal asm("gotvrTouchFilterOriginal")=nullptr;
__attribute__((used)) static void *gotvrTouchFilterKeep asm("gotvrTouchFilterKeep")=nullptr;
__attribute__((used)) static std::atomic<unsigned char> gotvrTouchAdditionalFilter asm("gotvrTouchAdditionalFilter"){0};
static_assert(std::atomic<unsigned char>::is_always_lock_free,"native selector writes a single flag");
}
__attribute__((naked)) static void selectVirtualDevice() {
    __asm__ volatile(
        "testb %dl,%dl\n\t"
        "jne 1f\n\t"
        "cmpq gotvrTouchOwnedDevice(%rip),%rdi\n\t"
        "jne 1f\n\t"
        "movb $1,gotvrTouchAdditionalFilter(%rip)\n\t"
        "jmpq *gotvrTouchFilterKeep(%rip)\n"
        "1: jmpq *gotvrTouchFilterOriginal(%rip)\n");
}

static bool focusedTouch() {
    if(!S || g_padHook!=padImpl || g_playFlat || g_cfg.xr!=4)return false;
    bool active=false,touch=false;LONG64 samples=0;
    if(!gvRead(&S->inSeq,[&]{
        active=S->inActive!=0;samples=S->inSamples;
        touch=legacyOrQuest2(S->inProfile[0]) || legacyOrQuest2(S->inProfile[1]);
    }))return false;
    return freshness.update(GetTickCount64(),(uint64_t)samples,active && touch);
}

static void forwardRumble(u8 *pad,bool suppressed,bool physical) {
    if(!pad[0xfc])return;
    const float low=read<float>(pad+0xec),high=read<float>(pad+0xf0);
    auto speed=[](float a)->WORD {return WORD((a>1.f?1.f:a>0.f?a:0.f)*65535.f);};
    const XINPUT_VIBRATION vibration{speed(low),speed(high)};
    if(!suppressed && physical){
        // Preserve an alternate real provider's vibration. XInputSetState
        // already feeds XR when the game's provider resolves to our own DLL.
        using SetState=DWORD (WINAPI *)(DWORD,const XINPUT_VIBRATION *);
        const auto nativeSet=read<SetState>(g_base+GV_RVA(0x19b2690));
        if(nativeSet){
            const auto before=g_vrPadRumbles;
            nativeSet(0,&vibration);
            if(before==g_vrPadRumbles)rumbleImpl(0,&vibration);
        }else rumbleImpl(0,&vibration);
    }else rumbleImpl(0,&vibration);
    pad[0xfc]=0;
}

static bool poll(u8 *pad) {
    if(read<DWORD>(pad+slotOffset)!=0)return original(pad);
    gotvrTouchOwnedDevice=nullptr;
    const bool suppressed=!g_base[nativeGateRva];
    const auto provider=read<GetState>(g_base+getStateRva);
    if(g_base[loaderReadyRva]==0 || !provider){
        const bool previous=supplied;supplied=false;haveLastVr=false;
        // The native poll suppresses unchanged packet numbers. On handoff
        // force it to read the actual first physical packet, even if it is zero.
        if(previous)write(pad+packetOffset,~DWORD(0));
        return original(pad);
    }
    bool probed=false,connected=false;
    if(!suppressed && (provider!=classified || !bypassesProxy)){
        const auto before=g_vrPadReads;
        connected=original(pad);probed=true;
        // An overlay can wrap our export and still deliver input normally.
        // Use its real call chain to distinguish that from a second XInput DLL.
        classified=provider;bypassesProxy=before==g_vrPadReads;
        if(!bypassesProxy || connected){supplied=false;haveLastVr=false;return connected;}
    }
    if(!focusedTouch()){
        if(supplied)write(pad+packetOffset,~DWORD(0));
        supplied=false;haveLastVr=false;return probed?connected:original(pad);
    }

    XS sample{};static bool cachedPhysical=false;bool physical=false;
    if(g_freezeNow.load(std::memory_order_relaxed) && haveLastVr){sample=lastVr;physical=cachedPhysical;}
    else{
        const auto before=g_vrPadReads;
        if(!suppressed && !probed)physical=provider(0,&sample)==ERROR_SUCCESS;
        // Only the virtual sample enters a suppressed native slot. Its real
        // physical controller already has its own independently updated driver.
        if(g_vrPadReads==before && !padImpl(0,(u8*)&sample,physical) && !physical){
            haveLastVr=false;supplied=false;return original(pad);
        }
        lastVr=sample;haveLastVr=true;cachedPhysical=physical;
    }
    deliver(pad,api,sample.packet,sample.g,!supplied || suppressed!=wasSuppressed);
    forwardRumble(pad,suppressed,physical);
    const unsigned route=suppressed?1u:2u;
    if(!(reported & route)){
        reported|=route;
        logf("controls: recovered Touch player 1 at the native poll (%s)",suppressed?"game suppressed XInput":"game XInput provider bypassed proxy");
    }
    if(suppressed || !physical)gotvrTouchOwnedDevice=pad;
    supplied=true;wasSuppressed=suppressed;
    return true;
}

static void install() {
    const Sig checks[]={
        {"native XInput poll",pollRva,(game_layout::updated ? "40 53 48 83 EC 50 48 8B 05 E3 54 50 01" : "40 53 48 83 EC 50 48 8B 05 53 01 4F 01")},
        {"native XInput disable branch",GV_RVA(0x498055),(game_layout::updated ? "80 3D 00 2B 00 01 00 0F 84 27 03 00 00" : "80 3D 00 D9 FE 00 00 0F 84 27 03 00 00")},
        {"native XInput GetState",GV_RVA(0x498076),(game_layout::updated ? "FF 15 0C F5 52 01" : "FF 15 0C A6 51 01")},
        {"native XInput per-slot index",GV_RVA(0x498070),"8B 89 1C 01 00 00"},
        {"native XInput advance",GV_RVA(0x4980e7),"48 8D BB 80 00 00 00 48 8B CB 48 8B D7 E8 57 F4 FF FF"},
        {"native button accumulator",buttonRva,"41 8D 81 70 FE FF FF 4D 8D 0C 80 41 8B 04 80"},
        {"native previous-button advance",advanceRva,(game_layout::updated ? "66 0F 6F 0D 58 97 C8 00 48 8B C2 B9 03 00 00 00" : "66 0F 6F 0D 58 75 C7 00 48 8B C2 B9 03 00 00 00")},
        {"native XInput axis mapper",axisRva,"40 55 48 8B EC 48 83 EC 20 45 0F BF D1 85 D2"},
        {"native XInput packet/ownership",GV_RVA(0x498321),"08 43 78 8B 44 24 30 89 83 18 01 00 00"},
        {"native XInput device priority",GV_RVA(0x44b9e6),(game_layout::updated ? "44 88 0D 6F F1 04 01" : "44 88 0D 6F 9F 03 01")},
        {"native backend filter and disconnect",GV_RVA(0x44bcd0),"84 D2 0F 85 CF FD FF FF 48 8B CF E8 30 B7 04 00 40 88 6F 79"},
        {"native accepted device continuation",GV_RVA(0x44baa7),"45 84 C0 74 07 48 FF 83 30 06 00 00"},
    };
    for(const auto &sig:checks)if(!checkSig(sig)){
        logf("controls: native Touch recovery unavailable (unrecognized %s)",sig.name);return;
    }
    api={(Native::Advance)(g_base+advanceRva),(Native::Button)(g_base+buttonRva),(Native::Axis)(g_base+axisRva)};
    const auto result=MH_CreateHook(g_base+pollRva,(void*)poll,(void**)&original);
    if(result==MH_OK){
        gotvrTouchFilterKeep=g_base+GV_RVA(0x44baa7);
        const auto filter=MH_CreateHook(g_base+GV_RVA(0x44bcd0),(void*)selectVirtualDevice,&gotvrTouchFilterOriginal);
        logf("controls: native Touch backend selection %s",MH_StatusToString(filter));
    }
    logf("controls: native Touch player-one delivery %s",MH_StatusToString(result));
}
}

