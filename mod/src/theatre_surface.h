#pragma once
#include <cstdint>

namespace theatre_surface {
template<class Image>
bool reusable(const Image (&shown)[2],const Image (&next)[2],uint32_t epoch,
              uint32_t flatTheatreFlags,bool leftReleased,bool rightReleased){
    if(!leftReleased||!rightReleased)return false;
    for(int eye=0;eye<2;++eye){
        const auto &a=shown[eye],&b=next[eye];
        if(!a.valid||!b.valid||a.epoch!=epoch||b.epoch!=epoch||
           (b.flags&flatTheatreFlags)!=flatTheatreFlags||a.flags!=b.flags||
           !a.fence||a.fence!=b.fence||a.tex!=b.tex||a.frame!=b.frame||
           a.guideCutSerial!=b.guideCutSerial)return false;
    }
    return true;
}
}
