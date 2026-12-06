// The tracker publishes the payment belonging to its newest physical stroke.
// Only a new native Y request can bind/replace the separate in-flight payment.
static std::atomic<u64> paidStroke{0},issuedPaidStroke{0};
static training_charge_move::Lease paidMove, observedPreparation;
// When several authored rows can play Piercing, remember the row actually
// chosen on an unmodified charged release against this same training partner.
struct NativeThrustRoute {
    training_thrust::Context owner{};training_charge_move::Table table{};
    uintptr_t prep=0,partner=0,charged=0;bool conflict=false;
    bool matches(training_thrust::Context c,const training_charge_move::Table& t,uintptr_t start,uintptr_t target)const{
        // Native row buffers can be rebuilt between strokes. The weapon's authored
        // mode array, preparation, owner and actual partner must still be identical.
        // bindPaidPreparation re-reads the live candidate's class before using it.
        return target&&target==partner&&start==prep&&table.component==t.component&&
            table.modes==t.modes&&table.count==t.count&&training_contact::same(owner,c);
    }
};
static NativeThrustRoute nativeThrustRoute;
using SetTrainingMove=uintptr_t(*)(u8*,u8*,u8*);
static SetTrainingMove originalTrainingMove=nullptr;
static bool chargeMoveRead(uintptr_t address,void*value,size_t bytes){
    return address&&gv_safe_copy(value,reinterpret_cast<const void*>(address),bytes);
}
// Caller holds the training lock. A charged VR swing must already exist. The
// native button is never armed merely because a player is holding a trigger.
static bool ownsPaidInput(training_thrust::Context c,u64 now,u64 serial,u64 stroke){
    return stroke&&request.stroke==stroke&&request.inputSerial==serial&&serial==inputSerial&&
        inputKind==2&&request.current(c,now)&&training_contact::same(c,inputOwner);
}
static bool preparingPaidInput(training_thrust::Context c,u64 now,u64 seq,u64 stroke){
    // start() publishes an owned Y before noteInput() records its type. Its
    // genuine native down edge may run in that gap. It cannot release a button
    // or select an attack until noteInput subsequently agrees on this serial.
    return seq&&inputSerial!=seq&&stroke&&request.inputSerial==seq&&request.stroke==stroke&&
        request.holding(c,now)&&!request.launched;
}
static bool samePaidPartner(const training_charge_move::Lease& move,training_thrust::Context c){
    return !move.learnedPartner||(contactGate.serial==move.serial&&contactGate.stroke==move.stroke&&
        contactGate.kind==2&&contactGate.target==move.learnedPartner&&training_contact::same(contactGate.owner,c));
}
static bool paidRelease(training_thrust::Context c,u64 now,u64 serial){
    const u64 stroke=issuedPaidStroke.load();
    return paidMove.owns(c,serial,stroke)&&samePaidPartner(paidMove,c)&&ownsPaidInput(c,now,serial,stroke);
}
// The authoritative prep action and runtime mode data can arrive on different
// updates. Only the native game thread reads the table. A paid stroke gets up
// to five refresh scans; after the first three samples the final two back off.
struct PaidRefresh {
    u64 serial=0,stroke=0,nextAt=0;
    uintptr_t component=0,mode=0;
    unsigned attempts=0;bool finished=false,waitingForTouch=false,checkedTouch=false;
};
static PaidRefresh paidRefresh;
static u64 creditedSerial=0;
static bool engineChargeTime(uint32_t&time){
    return g_base&&chargeMoveRead((uintptr_t)g_base+GV_RVA(0x1489DF4),&time,sizeof time);
}
static auto readChargeTime=&engineChargeTime;
static void creditPreparedMode(training_thrust::Context c,u64 seq,u64 stroke,u8*comp,uintptr_t active){
    if(creditedSerial==seq)return;
    uintptr_t current=0;uint32_t time=0,start=0,credited=0;
    if(!chargeMoveRead((uintptr_t)comp+0x5e8,&current,sizeof current)||current!=active||
       !readChargeTime(time)||!chargeMoveRead((uintptr_t)comp+0x5f0,&start,sizeof start)||
       !training_charge_move::creditedStart(time,start,credited))return;
    AcquireSRWLockExclusive(&lock);
    if(request.prepared&&!request.launched&&seq==vrin::nForced.load()&&stroke==issuedPaidStroke.load()&&
       ownsPaidInput(c,GetTickCount64(),seq,stroke)){
        // This private gadget and timestamp belong to the game's active
        // wooden heavy preparation. The game still selects its own follow-up.
        std::memcpy(comp+0x5f0,&credited,sizeof credited);creditedSerial=seq;
    }
    ReleaseSRWLockExclusive(&lock);
}
// Called after the game's genuine Piercing launch. The game publishes both
// the active mode and its associated runtime row before launching its action.
static int observeNativeThrust(training_thrust::Context c,u64 serial,u64 stroke,u8*instance){
    if(!instance||GetCurrentThreadId()!=t_tick.load())return -1;
    AcquireSRWLockShared(&lock);
    const auto prep=observedPreparation;const auto touch=contactGate;
    const bool eligible=prep.owns(c,serial,stroke)&&request.launched&&
        ownsPaidInput(c,GetTickCount64(),serial,stroke)&&touch.serial==serial&&touch.stroke==stroke&&
        touch.kind==2&&touch.target&&training_contact::same(c,touch.owner)&&
        !(paidMove.owns(c,serial,stroke)&&paidMove.committed);
    ReleaseSRWLockShared(&lock);
    if(!eligible)return -1;
    uintptr_t actor=0,definition=0,active=0,row=0;u64 action=0;
    const auto table=training_charge_move::table(c,prep.table.component,chargeMoveRead);
    if(!table.same(prep.table)||!chargeMoveRead((uintptr_t)instance+0x38,&actor,8)||actor!=c.hero||
       !chargeMoveRead((uintptr_t)instance+0x28,&definition,8)||!definition||
       !chargeMoveRead(definition+0x18,&action,8)||action!=training_thrust::piercingAction||
       !chargeMoveRead(table.component+0x5e8,&active,8)||!chargeMoveRead(table.component+0x600,&row,8))return -1;
    const int index=table.index(active);
    if(active==prep.prep||index<0||row!=table.runtime+0x58*index||
       training_charge_move::role(table,index,chargeMoveRead)!=training_charge_move::Piercing)return -1;
    int learned=-1;
    AcquireSRWLockExclusive(&lock);
    if(serial==vrin::nForced.load()&&stroke==issuedPaidStroke.load()&&observedPreparation.owns(c,serial,stroke)&&
       contactGate.target==touch.target&&contactGate.serial==serial&&request.launched){
        if(!nativeThrustRoute.matches(c,table,prep.prep,touch.target))
            nativeThrustRoute={c,table,prep.prep,touch.target,active,false};
        else if(nativeThrustRoute.charged!=active)nativeThrustRoute.conflict=true;
        learned=nativeThrustRoute.conflict?-2:index;
    }
    ReleaseSRWLockExclusive(&lock);
    return learned;
}
enum class PaidBinding { Waiting, AtContact, Finished };
static PaidBinding bindPaidPreparation(training_thrust::Context c,u64 seq,u64 stroke,u8*comp,uintptr_t active,bool*confirmedPrep=nullptr){
    if(confirmedPrep)*confirmedPrep=false;
    const auto table=training_charge_move::table(c,(uintptr_t)comp,chargeMoveRead);
    const auto role=training_charge_move::role(table,table.index(active),chargeMoveRead);
    if(role==training_charge_move::Unknown)return PaidBinding::Waiting;
    if(role!=training_charge_move::Preparation)return PaidBinding::Finished;
    if(confirmedPrep)*confirmedPrep=true;
    creditPreparedMode(c,seq,stroke,comp,active);
    bool ambiguous=false;
    uintptr_t special=training_charge_move::uniquePiercing(table,chargeMoveRead,&ambiguous),partner=0;
    AcquireSRWLockExclusive(&lock);
    const u64 now=GetTickCount64();
    if(seq==vrin::nForced.load()&&stroke==issuedPaidStroke.load()&&!paidMove.owns(c,seq,stroke)&&
       (ownsPaidInput(c,now,seq,stroke)||preparingPaidInput(c,now,seq,stroke))){
        observedPreparation={c,table,active,0,seq,stroke,false};
        const bool currentTouch=contactGate.serial==seq&&contactGate.stroke==stroke&&contactGate.kind==2&&
            training_contact::same(c,contactGate.owner);
        if(!special&&ambiguous&&currentTouch&&!nativeThrustRoute.conflict&&
           nativeThrustRoute.matches(c,table,active,contactGate.target)){
            const auto seen=nativeThrustRoute.charged;
            if(training_charge_move::role(table,table.index(seen),chargeMoveRead)==training_charge_move::Piercing){
                special=seen;partner=contactGate.target;
            }
        }
        if(special)paidMove={c,table,active,special,seq,stroke,false,partner};
    }
    const bool mayLearnAtContact=ambiguous&&!nativeThrustRoute.conflict&&
        nativeThrustRoute.matches(c,table,active,nativeThrustRoute.partner)&&contactGate.serial!=seq;
    ReleaseSRWLockExclusive(&lock);
    if(mayLearnAtContact&&!special)return PaidBinding::AtContact;
    return special||ambiguous?PaidBinding::Finished:PaidBinding::Waiting;
}
static void refreshPaidMove(){
    const u64 stroke=issuedPaidStroke.load();
    if(!stroke||fp::rigKind.load()!=634||GetCurrentThreadId()!=t_tick.load())return;
    const u64 seq=vrin::nForced.load();
    if(!seq)return;
    const u64 now=GetTickCount64();
    const bool same=paidRefresh.serial==seq&&paidRefresh.stroke==stroke;
    if(same&&paidRefresh.finished&&paidRefresh.checkedTouch)return;
    AcquireSRWLockShared(&lock);
    const auto owner=request.owner;
    const bool touching=contactGate.serial==seq&&contactGate.stroke==stroke&&contactGate.kind==2;
    const bool newTouch=touching&&(!same||!paidRefresh.checkedTouch);
    const bool due=request.prepared&&!request.launched&&request.holding(owner,now)&&
        ownsPaidInput(owner,now,seq,stroke)&&!paidMove.owns(owner,seq,stroke);
    const bool readyForTouch=!same||!paidRefresh.waitingForTouch||
        (contactGate.serial==seq&&contactGate.stroke==stroke&&contactGate.kind==2);
    ReleaseSRWLockShared(&lock);
    if(!due||!readyForTouch)return;
    // The blade contact and the gadget's native input run on different callbacks.
    // An exhausted pre-contact scan must not discard the first real touch.
    if(same&&!newTouch&&(paidRefresh.finished||(!paidRefresh.waitingForTouch&&now<paidRefresh.nextAt)))return;
    const auto c=context();
    if(!training_contact::same(c,owner))return;
    if(!same){paidRefresh={};paidRefresh.serial=seq;paidRefresh.stroke=stroke;}
    uintptr_t combat=0,comp=0,active=0;
    if(!chargeMoveRead(c.hero+0x9c8,&combat,8)||!combat||
       !chargeMoveRead(combat+0x570,&comp,8)||!comp||
       !chargeMoveRead(comp+0x5e8,&active,8)||!active)return;
    if((paidRefresh.component&&paidRefresh.component!=comp)||(paidRefresh.mode&&paidRefresh.mode!=active)){
        paidRefresh.finished=true;return;
    }
    paidRefresh.component=comp;++paidRefresh.attempts;
    bool confirmedPrep=false;
    const auto result=bindPaidPreparation(c,seq,stroke,(u8*)comp,active,&confirmedPrep);
    if(confirmedPrep)paidRefresh.mode=active;
    if(touching)paidRefresh.checkedTouch=true;
    paidRefresh.waitingForTouch=result==PaidBinding::AtContact;
    paidRefresh.finished=result==PaidBinding::Finished||(paidRefresh.attempts>=5&&!paidRefresh.waitingForTouch);
    paidRefresh.nextAt=now+(paidRefresh.attempts<3?1:paidRefresh.attempts==3?32:64);
}
static uintptr_t applyTrainingMove(u8*comp,u8*mode,u8*params,bool inputPath){
    auto original=[&](){return originalTrainingMove(comp,mode,params);};
    const u64 stroke=issuedPaidStroke.load();
    if(!stroke||!inputPath||!comp||!mode||!params||fp::rigKind.load()!=634||
       GetCurrentThreadId()!=t_tick.load())return original();
    const auto c=context();const u64 now=GetTickCount64(),seq=vrin::nForced.load();
    AcquireSRWLockShared(&lock);
    const bool current=ownsPaidInput(c,now,seq,stroke);
    const bool preparing=preparingPaidInput(c,now,seq,stroke);
    const auto prior=paidMove;
    ReleaseSRWLockShared(&lock);
    if(!current&&!preparing)return original();
    if(!prior.owns(c,seq,stroke)){
        // Native down edge must genuinely enter this weapon's own heavy-start
        // before inspecting the active mode and its finalized runtime rows.
        const auto out=original();
        uintptr_t active=0;
        if(!chargeMoveRead((uintptr_t)comp+0x5e8,&active,8)||active!=(uintptr_t)mode)return out;
        bindPaidPreparation(c,seq,stroke,comp,active);
        return out;
    }
    if(!current||prior.committed)return original();
    const auto table=training_charge_move::table(c,(uintptr_t)comp,chargeMoveRead);
    if(!table.same(prior.table)||
       training_charge_move::role(table,table.index((uintptr_t)mode),chargeMoveRead)!=training_charge_move::PlainHeavy)return original();
    uintptr_t active=0;
    if(!chargeMoveRead((uintptr_t)comp+0x5e8,&active,8)||active!=prior.prep||
       training_charge_move::role(table,table.index(prior.charged),chargeMoveRead)!=training_charge_move::Piercing)
        return original();
    AcquireSRWLockExclusive(&lock);
    const bool take=seq==vrin::nForced.load()&&stroke==issuedPaidStroke.load()&&
        ownsPaidInput(c,GetTickCount64(),seq,stroke)&&paidMove.owns(c,seq,stroke)&&samePaidPartner(paidMove,c)&&!paidMove.committed;
    if(take)paidMove.committed=true;
    ReleaseSRWLockExclusive(&lock);
    if(!take)return original();
    // Same native release, component and transition parameters. SetMode now
    // initializes the complete authored Piercing mode, including its callbacks
    // and paired move. The native planner can still block or reject its hit.
    return originalTrainingMove(comp,reinterpret_cast<u8*>(prior.charged),params);
}
static uintptr_t selectTrainingMove(u8*comp,u8*mode,u8*params){
    const bool inputPath=(u8*)__builtin_return_address(0)==g_base+GV_RVA(0xB2114C);
    return applyTrainingMove(comp,mode,params,inputPath);
}
