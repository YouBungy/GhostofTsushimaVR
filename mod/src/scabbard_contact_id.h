#pragma once
#include <cstdint>

namespace scabbard_pair {
constexpr std::uint64_t idBase=0x5343000000000000ull;
inline std::uint64_t casingId(std::uint64_t serial){return idBase|((serial&0xffffffffull)<<8);}
inline bool handPad(std::uint64_t serial,std::uint64_t surface){
    return surface>=casingId(serial)+128 && surface<=casingId(serial)+255;
}
inline std::uint64_t acousticPair(int side,std::uint64_t surface,bool hand,bool casing){
    if((surface>>40)!=(idBase>>40))return 0;
    const unsigned part=unsigned(surface&255u);
    const bool right=side==1 && part<32 && !casing;
    const bool left=side==0 && (hand ? part>=128 && !casing : part>=32 && part<128 && casing);
    return right||left?surface&~std::uint64_t(255):0;
}
}
