#pragma once
#include <cstddef>
#include <cwchar>
#include <cstdint>

namespace avatar_rig {
// Model addresses can be reused after loads. A monotonic validation epoch is
// part of ownership; the diagnostic counters are deliberately not used here.
struct Owner {
    uintptr_t model=0;
    uint64_t epoch=0;
    int joints=0;
    bool valid() const { return model && epoch && joints>0; }
    bool matches(const Owner &other) const {
        return valid() && other.valid() && model==other.model &&
            epoch==other.epoch && joints==other.joints;
    }
};
// Calibration can survive reloading the same avatar, but transient poses cannot.
// The initial unsuffixed INI calibration belongs to adult Jin. Unknown rigs never
// get either known rig's calibration merely because an address was reused.
template<class T> struct CalibrationBank {
    Owner owner{};
    int kind=0;
    bool initialized=false;
    T adult{},child{};
    bool enter(const Owner &next,int nextKind,T &value) {
        if(owner.matches(next) && kind==nextKind)return false;
        if(!initialized){adult=value;initialized=true;}
        else if(kind==655)adult=value;
        else if(kind==634)child=value;
        value=nextKind==655?adult:nextKind==634?child:T{};
        owner=next;kind=nextKind;
        return true;
    }
};
// Captured training actor: validate topology as well as count. These attachment
// identities were observed on slot 41 (hip) and slot 7 (held training sword).
inline bool youngJin(const int16_t *parents,int count) {
    return parents && count==634 && parents[0]==-1 && parents[9]==8 &&
        parents[15]==14 && parents[78]==15 && parents[582]==4 &&
        parents[583]==582 && parents[616]==0 && parents[633]==632;
}
inline bool youngLegs(const int16_t *parents,int count,int out[2][3]) {
    if(!out || !youngJin(parents,count) || parents[586]!=2 || parents[587]!=586 ||
       parents[588]!=587 || parents[601]!=2 || parents[602]!=601 || parents[603]!=602)return false;
    out[0][0]=586;out[0][1]=587;out[0][2]=588;
    out[1][0]=601;out[1][1]=602;out[1][2]=603;
    return true;
}
// The native inventory attaches young Jin's training sword to slot7/socket616
// and its hip counterpart to slot41/socket583. On his rig adult591/592 are leg
// helpers. kind634 must come from the verified topology, not count alone.
inline bool swordAttachment(int kind,int slot,int joint) {
    if(kind==634)return (slot==7 || slot==41) && (joint==582 || joint==583 || joint==616);
    return joint==591 || joint==592 || joint==637; // preserve the adult inventory rule
}
// Native skin-instance -> template -> parents path, observed on the training
// model and the adult palette producer. Called on model validation, never per eye.
template<class Read>
int knownHead(uintptr_t model,int count,Read read) {
    if(!model)return -1;
    if(count==655)return 123; // preserve the established adult selection
    if(count!=634)return -1;
    uintptr_t instance=0,skin=0,table=0;
    auto ptr=[&](uintptr_t base,size_t offset,uintptr_t &out) {
        return base>=0x10000 && base<=UINTPTR_MAX-offset &&
            read(base+offset,&out,sizeof out) && out>=0x10000;
    };
    if(!ptr(model,0x2f8,instance)||!ptr(instance,0x660,skin)||!ptr(skin,0x48,table))return -1;
    int16_t parents[634];
    return read(table,parents,sizeof parents)&&youngJin(parents,count)?78:-1;
}
// The historical unsuffixed calibration belongs to the adult rig. A smaller
// actor must not replace it merely because its neck was detected successfully.
inline void headCacheKey(wchar_t *out,size_t size,const wchar_t *field,int joints) {
    if(joints==655)std::swprintf(out,size,L"%ls",field);
    else std::swprintf(out,size,L"%ls_rig_%d",field,joints);
}
inline bool legacyHeadMatches(int joints,int savedCount,int savedHead) {
    return joints>0 && savedCount==joints && savedHead>=0 && savedHead<joints;
}
}
