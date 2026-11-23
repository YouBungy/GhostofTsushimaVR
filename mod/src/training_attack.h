#pragma once
#include <cstdint>
#include <cstring>

// Native young-Jin wooden-sword heavy contact. This is a separate profile, not
// a rename of the saved adult "heavy" (which can actually be Piercing Strike).
// The native receiver still determines health loss, guard and tutorial outcomes.
namespace training_attack {
constexpr uint64_t heavyId=0x522baba1b8c7943cull;
constexpr uint64_t thrustId=0x150cf80d26dc7606ull;
constexpr uint64_t heavyTags[]={0x2aa56e558ull,0xf2874a9522ull,0x10b270f67787a36bull,
                                0x2aa56e558ull,0x28b520819ull,0x952af76ac350aea3ull};
constexpr uint64_t thrustTags[]={0x2aa56e558ull,0xf2874a9522ull,0x10b270f67787a36bull,
                                0x2aa56e558ull,0x2d08a123full,0x952af76ac350aea3ull,0xe30fa22201ef0978ull};
template<class T> inline void put(uint8_t *p,unsigned offset,T value){std::memcpy(p+offset,&value,sizeof value);}
template<class T> inline T get(const uint8_t *p,unsigned offset){T value;std::memcpy(&value,p+offset,sizeof value);return value;}

// Operate on an owned copy only. No pointers from a recorded process are used;
// the existing resolver supplies this actor's component, definition and weapon.
// A guarded/counter/kill record and every adult/light path remain untouched.
inline bool ordinaryHeavy(int rig,bool equipped,bool heavy,bool guarded,bool kill,
                          uint8_t *record,uint64_t *tags,int &count) {
    if(rig!=634 || !equipped || !heavy || guarded || kill || !record || !tags)return false;
    put<uint32_t>(record,0x30,0x545f);
    put<int32_t>(record,0x34,-1); // new contact; never reuse a native duplicate-hit key
    put<uint32_t>(record,0x38,2);
    put<uint32_t>(record,0x3c,0x100);
    put<uint32_t>(record,0x40,0);
    put<uint64_t>(record,0x70,heavyId);
    put<uint64_t>(record,0x80,heavyId);
    put<float>(record,0xe0,25.f);
    put<float>(record,0xe4,0.f);
    put<float>(record,0xe8,50.f);
    put<float>(record,0xec,0.f);
    count=int(sizeof heavyTags/sizeof heavyTags[0]);
    std::memcpy(tags,heavyTags,sizeof heavyTags);
    put<int32_t>(record,0xf8,count);
    put<int32_t>(record,0xfc,0);
    put<int32_t>(record,0x100,5);
    put<int32_t>(record,0x104,count);
    return true;
}
// Separate native Piercing profile, captured from the owner's training scene.
// It requires an existing Piercing record so an unknown attack definition cannot
// masquerade as a thrust. Adult native records pass through without adaptation.
inline bool thrust(int rig,bool equipped,bool guarded,bool kill,
                   uint8_t *record,uint64_t *tags,int &count) {
    if(!record || get<uint64_t>(record,0x70)!=thrustId || get<uint64_t>(record,0x80)!=thrustId)return false;
    if(!ordinaryHeavy(rig,equipped,true,guarded,kill,record,tags,count))return false;
    put<uint64_t>(record,0x70,thrustId);put<uint64_t>(record,0x80,thrustId);
    put<float>(record,0xe0,75.f);put<float>(record,0xe8,6.25f);
    count=int(sizeof thrustTags/sizeof thrustTags[0]);std::memcpy(tags,thrustTags,sizeof thrustTags);
    put<int32_t>(record,0xf8,count);put<int32_t>(record,0x104,count);
    return true;
}
}
