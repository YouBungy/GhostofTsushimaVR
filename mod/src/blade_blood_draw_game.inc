// Inside swd. The engine reads blood through 0x9d9a20. Its separate writable
// update view at 0x9d9a50 must always receive the actual native resource.
namespace clean_material {
static blade_blood::CleanMaterial visible;
using Lookup=uintptr_t(*)(uintptr_t,int);
using Deposit=void(*)(uintptr_t,int,const void*);
using Level=void(*)(uintptr_t,int,float);
static Lookup originalLookup=nullptr;
static Deposit originalDeposit=nullptr;
static Level originalLevel=nullptr;
static bool active=false;
static uintptr_t lookup(uintptr_t component,int channel){
    const uintptr_t stock=originalLookup(component,channel);
    if(channel!=1 || !visible.blade.load(std::memory_order_acquire))return stock;
    const uintptr_t empty=*(const uintptr_t*)(g_base+0x1ecee58);
    return visible.texture(component,channel,stock,empty?empty+0x18:0,fp::rigEpoch.load(),
                           g_renderEpoch.load());
}
static void deposit(uintptr_t component,int channel,const void* stamp){
    if(channel!=1 || !visible.blade.load(std::memory_order_acquire) || !stamp ||
       !(static_cast<const float*>(stamp)[0]>0.f)){originalDeposit(component,channel,stamp);return;}
    const uintptr_t held=visible.slot(component,fp::rigEpoch.load(),g_renderEpoch.load())>=0?visible.blade.load(std::memory_order_acquire):0;
    if(!held){originalDeposit(component,channel,stamp);return;}
    const uintptr_t prior=*(const uintptr_t*)(component+0xa8);
    const int count=prior?*(const int*)(prior+0x700):0;
    originalDeposit(component,channel,stamp);
    const uintptr_t current=*(const uintptr_t*)(component+0xa8);
    if(current){
        const int appended=*(const int*)(current+0x700);
        if(appended>count && appended<=16 && *(const float*)(current+(appended-1)*0x70+0x58)>0.f)
            visible.fresh(held,component);
    }
}
static void level(uintptr_t component,int channel,float value){
    if(channel!=1 || !visible.blade.load(std::memory_order_acquire)){originalLevel(component,channel,value);return;}
    const int index=visible.slot(component,fp::rigEpoch.load(),g_renderEpoch.load());
    if(index<0){originalLevel(component,channel,value);return;}
    const auto held=visible.blade.load(std::memory_order_acquire);
    const auto serial=visible.depositSerial[index].load(std::memory_order_acquire);
    originalLevel(component,channel,value);
    const uintptr_t state=*(const uintptr_t*)(component+0xa8);
    if(!state)return;
    const float applied=*(const float*)(state+0x710);
    if(value>0.f && applied>0.f)visible.fresh(held,component);
    else if(value==0.f && applied==0.f && *(const float*)(state+0x714)==0.f && *(const int*)(state+0x700)==0)
        visible.nativeClean(held,component,index,serial);

}
static void install(){
    if(!game_layout::updated || g_playFlat || g_cfg.xr!=4)return;
    if(!checkSig({"blood texture lookup",0x9d9a20,"48 63 C2 48 8B 84 C1 A0 00 00 00 48 85 C0 75 0C 48 8B 05 21 54 4F 01 48 83 C0 18 C3"}) ||
       !checkSig({"blood skin binding",0xab04ce,"BA 01 00 00 00 49 8B CD E8 45 95 F2 FF"}) ||
       !checkSig({"blood native deposit",0x9d6b30,"40 53 56 57 48 81 EC 00 01 00 00"}) ||
       !checkSig({"blood native level",0x9dabf0,"48 89 5C 24 08 57 48 83 EC 30"}) ||
       !checkSig({"blood level writes",0x9dac86,"F3 0F 11 B0 10 07 00 00 C7 80 00 07 00 00 00 00 00 00"}))return;
    const auto a=MH_CreateHook(g_base+0x9d9a20,(void*)lookup,(void**)&originalLookup);
    const auto b=MH_CreateHook(g_base+0x9d6b30,(void*)deposit,(void**)&originalDeposit);
    const auto c=MH_CreateHook(g_base+0x9dabf0,(void*)level,(void**)&originalLevel);
    active=a==MH_OK && b==MH_OK && c==MH_OK;
    logf("BLADE: clean material sampling %s (sample %s, deposit %s, level %s)",active?"ready":"unavailable",
         MH_StatusToString(a),MH_StatusToString(b),MH_StatusToString(c));
}
}
