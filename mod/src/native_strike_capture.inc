// Flat observer only. Copy native records while their pointers are valid;
// serialize on the existing worker. Never replay, replace saved attacks, or
// change native input. Action IDs and hit-record IDs are deliberately separate.
namespace native_strike_capture {
enum Kind { Launch=1,Stop=2,Hit=3 };
struct Event {
    int kind=0,targetClass=0,tagsCount=0,messages=0;
    u64 time=0,sequence=0,hero=0,target=0,action=0,id=0;
    u32 thread=0,epoch=0,flags=0;
    float healthBefore=0,healthAfter=0,damage=0;
    bool definitionOk=false,healthOk=false,actorStable=false,actionsOk=false;
    bool bindingOk=false,object68InComponent=false;
    int componentSlot=-1,object68Offset=-1;u32 recordVtableRva=0;
    int activeCount=0;u64 activeId[32]{},activeAction[32]{};
    u8 record[0x120]{},definition[0xB0]{},message[0x120]{};
    u64 tags[32]{};
};
static std::atomic<bool> enabled{false};
static std::atomic<u64> dropped{0};
static SRWLOCK lock=SRWLOCK_INIT;
static Event queue[256];static u64 queueWrite=0,queueRead=0,sequence=0;
struct Active {u64 hero=0,action=0,id=0;u32 epoch=0;};static Active active[32];
static wchar_t output[MAX_PATH]{};
static void push(Event event) {
    if(!enabled.load(std::memory_order_relaxed))return;
    if(!TryAcquireSRWLockExclusive(&lock)){++dropped;return;}
    if(queueWrite-queueRead==256){++dropped;ReleaseSRWLockExclusive(&lock);return;}
    event.sequence=++sequence;event.thread=GetCurrentThreadId();
    if(event.kind==Launch || event.kind==Stop){
        for(auto &a:active)if(a.epoch!=event.epoch || (a.hero==event.hero && a.action==event.action))a={};
        if(event.kind==Launch){bool found=false;for(auto &a:active)if(!a.action){a={event.hero,event.action,event.id,event.epoch};found=true;break;}if(!found)++dropped;}
    }
    queue[queueWrite++%256]=event;ReleaseSRWLockExclusive(&lock);
}
static void action(int kind,u8 *hero,u8 *act,u64 id) {
    if(!enabled.load(std::memory_order_relaxed) || !g_playFlat || !hero || hero!=fp::heroPtr())return;
    Event e{};e.kind=kind;e.time=GetTickCount64();e.epoch=g_renderEpoch.load();
    e.hero=(u64)hero;e.action=(u64)act;e.id=id;push(e);
}
struct Scope;static thread_local Scope *current=nullptr;
static int pointerOffset(const u8 *base,size_t size,u64 value){
    if(!base || !value || !readable(base,size))return -1;
    for(size_t off=0;off+8<=size;off+=8)if(*(const u64 *)(base+off)==value)return int(off);
    return -1;
}
struct Scope {
    Event e{};Scope *parent=nullptr;bool valid=false,attached=false;
    Scope(u8 *record,bool synthetic) {
        if(!enabled.load(std::memory_order_relaxed))return;
        parent=current;current=this;attached=true;
        if(!g_playFlat || synthetic || !record || !readable(record,0x120))return;
        auto *hero=fp::heroPtr(),*target=*(u8 **)(record+0x48);
        if(!hero || *(u8 **)(record+0x58)!=hero || !target || target==hero || !readable(target,8))return;
        const int cls=fp::classId(target);if(cls!=14 && cls!=16)return;
        const int count=*(int *)(record+0xF8);auto *tags=*(u64 **)(record+0xF0);
        if(count<0 || count>32 || (count && (!tags || !readable(tags,size_t(count)*8))))return;
        e.kind=Hit;e.time=GetTickCount64();e.epoch=g_renderEpoch.load();e.hero=(u64)hero;e.target=(u64)target;
        if(TryAcquireSRWLockShared(&lock)){
            e.actionsOk=true;
            for(const auto &a:active)if(a.action && a.hero==e.hero && a.epoch==e.epoch){
                e.activeId[e.activeCount]=a.id;e.activeAction[e.activeCount++]=a.action;
            }
            ReleaseSRWLockShared(&lock);
        }
        e.targetClass=cls;e.tagsCount=count;memcpy(e.record,record,0x120);
        // Record current native ownership, not a guessed future heap address.
        // These are the same pointer roots consumed by the saved-record replay.
        auto *component=*(u8 **)(record+0x60);
        auto *block=readable(hero+0x408,8)?*(u8 **)(hero+0x408):nullptr;
        if(component && readable(component,0x30) && fp::classId(component)==24 && *(u8 **)(record+0x78)==component){
            e.componentSlot=pointerOffset(block,0x800,(u64)component);
            const u64 object=*(u64 *)(record+0x68);
            if(object){
                e.object68Offset=pointerOffset(component,0x1000,object);e.object68InComponent=e.object68Offset>=0;
                if(e.object68Offset<0)e.object68Offset=pointerOffset(hero,0x8000,object);
            }
            const u64 vt=*(u64 *)record,base=(u64)g_base;
            if(vt>=base && vt-base<0x4000000)e.recordVtableRva=u32(vt-base);
            e.bindingOk=e.componentSlot>=0 && (!object || e.object68Offset>=0) && e.recordVtableRva!=0;
        }
        if(count)memcpy(e.tags,tags,size_t(count)*8);
        auto *holder=*(u8 **)(record+0x50);
        auto *def=holder && readable(holder,8)?*(u8 **)holder:nullptr;
        e.definitionOk=def && readable(def,0xB0);if(e.definitionOk)memcpy(e.definition,def,0xB0);
        e.healthOk=readable(target+0x1974,4);
        if(e.healthOk){e.healthBefore=*(float *)(target+0x1974);e.healthOk=std::isfinite(e.healthBefore);}
        valid=true;
    }
    Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
    ~Scope(){
        if(attached)current=parent;
        if(!valid)return;
        e.actorStable=(u64)fp::heroPtr()==e.hero && g_renderEpoch.load()==e.epoch;
        auto *target=(u8 *)e.target;
        e.healthOk=e.healthOk && e.actorStable && readable(target+0x1974,4);
        if(e.healthOk){e.healthAfter=*(float *)(target+0x1974);e.healthOk=std::isfinite(e.healthAfter);}
        push(e);
    }
};
static void message(u8 *target,u8 *msg) {
    if(!current || !current->valid || !msg || !readable(msg,0x120))return;
    auto &e=current->e;
    if((u64)target!=e.target || *(u64 *)(msg+0x48)!=e.hero)return;
    ++e.messages; // More than one composition is ambiguous; retain that fact.
    if(e.messages==1){memcpy(e.message,msg,0x120);e.flags=*(u32 *)(msg+0x90);e.damage=*(float *)(msg+0x94);}
}
static void hex(FILE *f,const void *data,size_t n){const auto *p=(const u8 *)data;for(size_t i=0;i<n;i++)fprintf(f,"%02x",p[i]);}
static void init(){
    wchar_t ini[MAX_PATH];swprintf(ini,MAX_PATH,L"%ls\\gotvr.ini",g_dir);
    enabled=g_playFlat && GetPrivateProfileIntW(L"gotvr",L"debug_heavy_stab_capture",0,ini)==1;
    if(!enabled)return;
    swprintf(output,MAX_PATH,L"%ls\\native-strikes-%lu-%llu.jsonl",g_dir,GetCurrentProcessId(),GetTickCount64());
    FILE *f=_wfopen(output,L"wx");if(!f){enabled=false;logf("NATIVE STRIKES: cannot create capture; disabled");return;}
    fprintf(f,"{\"schema\":1,\"record_bytes\":288,\"definition_bytes\":176,\"message_bytes\":288}\n");fclose(f);
    logf("NATIVE STRIKES: flat record capture enabled; attacks and calibration remain unchanged");
}
static void drain(){
    if(!enabled.load() || !output[0])return;
    Event batch[32];int n=0;
    AcquireSRWLockExclusive(&lock);
    while(queueRead<queueWrite && n<32)batch[n++]=queue[queueRead++%256];
    ReleaseSRWLockExclusive(&lock);
    static u64 reportedDrops=0;const u64 lost=dropped.load();
    if(!n && reportedDrops==lost)return;
    FILE *f=_wfopen(output,L"ab");if(!f){dropped+=n;logf("NATIVE STRIKES: capture write unavailable (%d events lost)",n);return;}
    fprintf(f,"{\"drops\":%llu}\n",lost);reportedDrops=lost;
    for(int i=0;i<n;i++){
        const auto &e=batch[i];
        fprintf(f,"{\"kind\":%d,\"seq\":%llu,\"ms\":%llu,\"thread\":%u,\"epoch\":%u,\"hero\":\"%llx\",\"target\":\"%llx\",\"action\":\"%llx\",\"action_id\":\"%016llx\"",
            e.kind,e.sequence,e.time,e.thread,e.epoch,e.hero,e.target,e.action,e.id);
        if(e.kind==Hit){
            fprintf(f,",\"target_class\":%d,\"definition_ok\":%s,\"actor_stable\":%s,\"health_ok\":%s,\"health_before\":%.9g,\"health_after\":%.9g,\"messages\":%d,\"flags\":%u,\"damage\":%.9g,\"record\":\"",
                e.targetClass,e.definitionOk?"true":"false",e.actorStable?"true":"false",e.healthOk?"true":"false",
                e.healthOk?e.healthBefore:0,e.healthOk?e.healthAfter:0,e.messages,e.flags,std::isfinite(e.damage)?e.damage:0);
            hex(f,e.record,sizeof e.record);fprintf(f,"\",\"definition\":\"");hex(f,e.definition,sizeof e.definition);
            fprintf(f,"\",\"message\":\"");hex(f,e.message,sizeof e.message);fprintf(f,"\",\"tags\":[");
            for(int j=0;j<e.tagsCount;j++)fprintf(f,"%s\"%016llx\"",j?",":"",e.tags[j]);
            fprintf(f,"],\"actions_ok\":%s,\"active\":[",e.actionsOk?"true":"false");
            for(int j=0;j<e.activeCount;j++)fprintf(f,"%s{\"action\":\"%llx\",\"id\":\"%016llx\"}",j?",":"",e.activeAction[j],e.activeId[j]);
            fprintf(f,"],\"binding_ok\":%s,\"component_root\":1032,\"component_slot\":%d,\"object68_offset\":%d,\"object68_in_component\":%s,\"record_vtable_rva\":%u",
                e.bindingOk?"true":"false",e.componentSlot,e.object68Offset,e.object68InComponent?"true":"false",e.recordVtableRva);
        }
        fprintf(f,"}\n");
    }
    const bool failed=ferror(f)!=0;
    if(fclose(f)!=0 || failed){++dropped;logf("NATIVE STRIKES: capture file write error");}
}
}
