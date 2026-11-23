#pragma once
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace particle_fov {
// Native pair, alternate-eye and AFW all widen the same visibility scalar.
// Only the particle simulation gets its authored value back. The camera and
// warp frusta retain their coverage; the ownership check below still decides
// whether the particle input is one of our writes.
inline bool restoreAuthored(int xr, bool flat) {
    return xr == 4 && !flat;
}
// Culling coverage is not an authored effect parameter. The native haze
// simulation uses tan(FOV/2) for both sprite size and camera-directed displacement.
// Retain the exact pair we own; a different camera or a newer native write wins.
class AuthoredFov {
    std::atomic<std::uintptr_t> owner{0};
    std::atomic<std::uint64_t> values{0};
public:
    void forget(std::uintptr_t camera) {
        owner.compare_exchange_strong(camera,0,std::memory_order_acq_rel);
    }
    void remember(std::uintptr_t camera,float authored,float coverage) {
        if(!camera||!std::isfinite(authored)||!std::isfinite(coverage)||
           authored<0.2f||coverage>3.0f||coverage<=authored) {
            forget(camera); return;
        }
        std::uint32_t a,b;std::memcpy(&a,&authored,4);std::memcpy(&b,&coverage,4);
        owner.store(0,std::memory_order_release);
        values.store(std::uint64_t(a)|(std::uint64_t(b)<<32),std::memory_order_release);
        owner.store(camera,std::memory_order_release);
    }
    float forSimulation(std::uintptr_t camera,float live) const {
        if(!camera||owner.load(std::memory_order_acquire)!=camera)return live;
        const auto pair=values.load(std::memory_order_acquire);
        if(owner.load(std::memory_order_acquire)!=camera)return live;
        const std::uint32_t a=std::uint32_t(pair),b=std::uint32_t(pair>>32);
        float authored,coverage;std::memcpy(&authored,&a,4);std::memcpy(&coverage,&b,4);
        return live==coverage?authored:live;
    }
};
}
