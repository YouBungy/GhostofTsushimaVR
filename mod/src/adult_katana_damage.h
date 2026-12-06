#pragma once
#include <cmath>
#include <cstdint>
namespace adult_katana_damage {
// The campaign's seven sword upgrades all add to MeleeDamage (stat 0x77).
// The native captured health inputs for a normal cut, ordinary Stone heavy,
// and Piercing Strike are 75, 75, and 225 on the same equipped adult.
constexpr int meleeDamageStat=0x77;
inline bool matchesMessage(float recorded,float equipped,std::uint64_t move,bool heavy){
    constexpr std::uint64_t firstLight=0x74bf08798839b183ull, nextLight=0x74bf08798839b184ull;
    constexpr std::uint64_t heavyMove=0x522baba1b8c7943cull;
    return std::isfinite(equipped) && equipped>0 && recorded==equipped &&
        (heavy?move==heavyMove:(move==firstLight || move==nextLight));
}
inline bool baseForContact(float meleeDamage,float swingScale,bool piercing,float& result){
    if(!std::isfinite(meleeDamage) || meleeDamage<=0 || !std::isfinite(swingScale) || swingScale<=0)return false;
    const float base=meleeDamage*(piercing?3.f:1.f)*swingScale;
    if(!std::isfinite(base) || base<=0)return false;
    result=base;
    return true;
}
}
