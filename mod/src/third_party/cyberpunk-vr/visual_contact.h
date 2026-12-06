#pragma once
// From dariulone/cyberpunk-vr-port, MIT (adjacent LICENSE), 6347b275.
// physhands/adjust.rs clips the drawn transform six times between a physical
// pose and the requested pose. The callback tests the actual rig at that fraction.
namespace cyberpunk_visual_contact {
template<class Clear>
inline float clearFraction(Clear &&clear) {
    if (clear(1.f)) return 1.f;
    float low = 0.f, high = 1.f;
    for (unsigned step=0; step<6; ++step) {
        const float middle = .5f*(low+high);
        if (clear(middle)) low=middle;
        else high=middle;
    }
    return low;
}
}
