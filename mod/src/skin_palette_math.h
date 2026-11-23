#pragma once
#include <cmath>

// Renderer-only matrix construction; does not modify the animation pose or its
// hidden-head freshness marker. Native inverse-bind/output are 3 rows x 4 columns;
// model pose and entity world use 4 row vectors. Camera origin is subtracted once.
namespace skin_palette_math {
inline bool build(const float *pose,const float *inverseBind,const float *world,
                  const float *origin,float *out) {
    if(!pose||!inverseBind||!world||!origin||!out)return false;
    for(unsigned i=0;i<16;++i)if(!std::isfinite(pose[i])||!std::isfinite(world[i]))return false;
    for(unsigned i=0;i<12;++i)if(!std::isfinite(inverseBind[i]))return false;
    for(unsigned i=0;i<3;++i)if(!std::isfinite(origin[i]))return false;
    float result[12];
    for(unsigned column=0;column<4;++column) {
        float model[3];
        for(unsigned axis=0;axis<3;++axis) {
            model[axis]=inverseBind[column]*pose[axis]+inverseBind[4+column]*pose[4+axis];
            model[axis]+=inverseBind[8+column]*pose[8+axis];
            if(column==3)model[axis]+=pose[12+axis];
        }
        for(unsigned axis=0;axis<3;++axis) {
            float v=model[0]*world[axis]+model[1]*world[4+axis];v+=model[2]*world[8+axis];
            if(column==3)v+=world[12+axis]-origin[axis];
            if(!std::isfinite(v))return false;
            result[axis*4+column]=v;
        }
    }
    for(unsigned i=0;i<12;++i)out[i]=result[i];return true;
}
}
