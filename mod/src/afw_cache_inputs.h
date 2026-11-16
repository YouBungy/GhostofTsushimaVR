#pragma once
#include <cstddef>
#include <cstring>
#include <type_traits>
// Compare actual input values, not a hash: a collision must never reuse a view.
// Append scalars/arrays explicitly so uninitialized struct padding is excluded.
namespace afw_cache {
struct Inputs {
    unsigned char bytes[2048]{};
    std::size_t used = 0;
    bool valid = true;
    template<class T> void add(const T &v) {
        static_assert(std::is_trivially_copyable<T>::value, "cache input must be a value");
        if (sizeof(v) > sizeof(bytes)-used) { valid=false; return; }
        std::memcpy(bytes+used, &v, sizeof(v)); used+=sizeof(v);
    }
    bool same(const Inputs &o) const {
        return valid && o.valid && used==o.used && !std::memcmp(bytes,o.bytes,used);
    }
    template<class C> void camera(const C &c) {
        add(c.pose.q); add(c.pose.p); add(c.fov); add(c.nearM);
        add(c.dW); add(c.dH); add(c.moveBit); add(c.heroBit);
    }
};
}
