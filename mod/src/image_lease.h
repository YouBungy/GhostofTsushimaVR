#pragma once
#include <cstdint>
// Transport ownership, independent of the GPU API. The integration supplies
// compare/exchange and retires reader ownership ONLY after its GPU fence.
// Generation is part of ownership: retiring an old texture cannot free a new one.
namespace image_lease {
enum Role : std::uint64_t { Free=0, Writer=1, Reader=2 };
inline std::uint64_t token(std::uint32_t generation, Role role) {
    return (std::uint64_t(generation)<<32)|role;
}
inline bool mayClaim(std::uint64_t state, std::uint32_t generation) {
    return !state || std::int32_t(generation-std::uint32_t(state>>32))>0;
}
template<class Atomic> bool claim(Atomic &state, std::uint32_t gen, Role role) {
    auto old=state.load();
    if (!gen || !mayClaim(old,gen)) return false;
    // One attempt: contention drops this candidate; no spinning in the VR path.
    return state.compare_exchange_strong(old,token(gen,role));
}
template<class Atomic> bool release(Atomic &state, std::uint32_t gen, Role role) {
    auto expected=token(gen,role);
    return state.compare_exchange_strong(expected,std::uint64_t(0));
}
struct Retirement {
    std::uint64_t fence=0;
    bool selected=false;
    bool ready(std::uint64_t completed) const { return !selected && completed>=fence; }
};
}
