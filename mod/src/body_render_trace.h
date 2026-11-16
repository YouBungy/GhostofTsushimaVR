#pragma once
#include <cmath>
#include <cstdint>
namespace body_render_trace {
// Diagnostic only. Keep the LAST camera observation of each frame, rather
// than measuring the early camera before the animation job has finished.
enum { Root, Pelvis, Neck, ShoulderL, ShoulderR, WristL, WristR, Count };
struct Sample { uint32_t frame=0,epoch=0,mask=0; int64_t time=0; float p[Count][3]{}; };
struct Result { uint32_t mask=0; float residual[Count]{}; };
// The engine stores model-to-world basis rows followed by its translation.
inline bool pointToWorld(const float *matrix, const float *local, float *world) {
    bool valid = true;
    for (int c = 0; c < 3; c++) {
        world[c] = matrix[12+c] + (local ? local[0]*matrix[c] + local[1]*matrix[4+c] + local[2]*matrix[8+c] : 0.0f);
        valid &= std::isfinite(world[c]);
    }
    return valid;
}

inline bool pointToCameraCm(const float *head, float unitsPerM, float *point) {
    if (!(unitsPerM > 0)) return false;
    float delta[3];
    for (int c = 0; c < 3; c++) delta[c] = (point[c] - head[12+c]) * 100.0f / unitsPerM;
    bool valid = true;
    for (int c = 0; c < 3; c++) {
        point[c] = delta[0]*head[4*c] + delta[1]*head[4*c+1] + delta[2]*head[4*c+2];
        valid &= std::isfinite(point[c]);
    }
    return valid;
}
struct Trace {
    Sample pending{},previous{}; bool havePending=false,havePrevious=false;
    float velocity[Count][3]{};uint32_t velocityMask=0;
    Result note(const Sample&s) {
        Result result;
        if(havePending && s.epoch==pending.epoch && s.frame==pending.frame){pending=s;return result;}
        if(havePending && havePrevious && pending.epoch==previous.epoch && pending.frame==previous.frame+1) {
            const double dt=double(pending.time-previous.time)*1e-9;
            const uint32_t common=pending.mask&previous.mask;
            if(dt>0 && dt<.2) {
                for(int j=0;j<Count;j++)if(common&(1u<<j)) {
                    float sum=0;
                    for(int c=0;c<3;c++) {
                        float step=pending.p[j][c]-previous.p[j][c];
                        float error=step-velocity[j][c]*float(dt);sum+=error*error;
                        velocity[j][c]=step/float(dt);
                    }
                    if((velocityMask&(1u<<j)) && std::isfinite(sum)){result.mask|=1u<<j;result.residual[j]=std::sqrt(sum);}
                }
                velocityMask=common;
            }else velocityMask=0;
        }else velocityMask=0;
        previous=pending;havePrevious=havePending;pending=s;havePending=true;
        return result;
    }
};
}
