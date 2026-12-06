#pragma once
#include <cmath>
#include <cstdint>

namespace support_grip {
// Both controllers come from the same OpenXR input packet, in tracking-space metres.
// The squeeze action can report a real release even if the pose is temporarily lost.
struct Sample {
    bool squeezeActive=false, leftTracked=false, rightTracked=false;
    float squeeze=0.f, separationCm=0.f;
};
inline bool tracked(bool available, uint32_t flags, const float p[3]) {
    return available && (flags&5u)==5u && std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);
}
inline Sample read(bool available, uint32_t leftFlags, float leftSqueeze, const float left[3],
                   uint32_t rightFlags, const float right[3]) {
    Sample s;
    s.squeezeActive=available && (leftFlags&16u) && std::isfinite(leftSqueeze);
    s.squeeze=leftSqueeze;
    s.leftTracked=tracked(available,leftFlags,left);
    s.rightTracked=tracked(available,rightFlags,right);
    if(s.leftTracked && s.rightTracked) {
        const float x=left[0]-right[0], y=left[1]-right[1], z=left[2]-right[2];
        s.separationCm=100.f*std::sqrt(x*x+y*y+z*z);
        if(!std::isfinite(s.separationCm)) s.rightTracked=false;
    }
    return s;
}
// A bridged grip preserves ownership, not permission to steer from a bad pose.
inline bool usable(const Sample& s) {
    return s.squeezeActive && s.leftTracked && s.rightTracked &&
        s.separationCm>=0.f && s.separationCm<=90.f;
}
// Keep the last bounded steering direction in the owning controller's frame.
// Never replay a world position. Follow the owner's translation/rotation now,
// easing out the support contribution only during a gap and back on recovery.
struct Steering {
    float local[3]{};
    bool have=false, recovering=false;
    float elapsed=0;
    void step(const float* owner, bool good, float dt, float* target) {
        float axes[3][3];
        for(int i=0;i<3;++i) {
            const float* row=owner+4*i;
            float len=std::sqrt(row[0]*row[0]+row[1]*row[1]+row[2]*row[2]);
            if(!(len>1e-6f && std::isfinite(len))) { *this={};return; }
            for(int j=0;j<3;++j) axes[i][j]=row[j]/len;
        }
        if(!good){recovering=true;elapsed=0;}
        const float delta=std::isfinite(dt) && dt>0 ? std::fmin(dt,.04f) : 0.f;
        if(have && recovering) {
            if(good) elapsed+=delta;
            float w=good ? std::fmin(1.f,elapsed/.080f) : 1.f-std::exp(-delta/.070f);
            float v[3],n=0;
            for(int j=0;j<3;++j) {
                const float prev=local[0]*axes[0][j]+local[1]*axes[1][j]+local[2]*axes[2][j];
                v[j]=prev+(target[j]-prev)*w;n+=v[j]*v[j];
            }
            if(n>1e-8f && std::isfinite(n))for(int j=0;j<3;++j)target[j]=v[j]/std::sqrt(n);
            if(w>=1.f) recovering=false;
        }
        for(int i=0;i<3;++i)local[i]=axes[i][0]*target[0]+axes[i][1]*target[1]+axes[i][2]*target[2];
        have=true;
    }
};
enum class Reason { None, Released, Stowed, Sheath, OtherItem, Far, NoAction, LeftPose, RightPose, Blade, Rail };
inline Reason reason(const Sample &s, bool drawn, bool sheath, bool otherItem,
                     bool leftReady, bool rightReady, bool bladeReady, bool railReady) {
    if(!drawn) return Reason::Stowed;
    if(sheath) return Reason::Sheath;
    if(otherItem) return Reason::OtherItem;
    if(s.squeezeActive && s.squeeze<.35f) return Reason::Released;
    if(!s.squeezeActive) return Reason::NoAction;
    if(!s.leftTracked || !leftReady) return Reason::LeftPose;
    if(!s.rightTracked || !rightReady) return Reason::RightPose;
    if(s.separationCm>90.f) return Reason::Far;
    if(!bladeReady) return Reason::Blade;
    if(!railReady) return Reason::Rail;
    return Reason::None;
}
struct Decision {
    Reason end=Reason::None, recovered=Reason::None;
    uint64_t durationMs=0;
};
struct Grace {
    Reason pending=Reason::None;
    uint64_t since=0;
    Decision update(Reason current,uint64_t now,unsigned allowance) {
        Decision d;
        if(current==Reason::Released || current==Reason::Stowed || current==Reason::Sheath || current==Reason::OtherItem) {
            pending=Reason::None; d.end=current; return d;
        }
        if(current==Reason::None) {
            if(pending!=Reason::None && now>=since) { d.recovered=pending; d.durationMs=now-since; }
            pending=Reason::None; return d;
        }
        if(pending==Reason::None || now<since) { pending=current; since=now; }
        d.durationMs=now-since;
        if(d.durationMs>=allowance) { d.end=current; pending=Reason::None; }
        return d;
    }
};
inline const char *description(Reason r) {
    switch(r) {
        case Reason::Released:return "you let go (left grip under 0.35)";
        case Reason::Stowed:return "the katana was no longer free in your hand";
        case Reason::Sheath:return "the left hand took the sheath";
        case Reason::OtherItem:return "the left hand took a throwable";
        case Reason::Far:return "the hands were over 90 cm apart";
        case Reason::NoAction:return "the left squeeze action was unavailable";
        case Reason::LeftPose:return "the left controller was not tracked";
        case Reason::RightPose:return "the right controller was not tracked";
        case Reason::Blade:return "the blade could not be placed";
        case Reason::Rail:return "the support attachment was unavailable";
        default:return "";
    }
}
} // namespace support_grip
