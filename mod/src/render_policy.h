#pragma once
#include <cmath>
#include <cstdint>
#include <initializer_list>
namespace render_policy {
inline bool nativeBacklogFull(uint64_t produced,uint64_t accepted) {
    return uint32_t(accepted)!=0 && uint32_t(produced>>32)==uint32_t(accepted>>32) &&
        int32_t(uint32_t(produced)-uint32_t(accepted))>=4;
}
// An unchanged native pair is a repeated display, not a new game capture.
// Retain the last released XR images instead of releasing new images without
// a corresponding guide publication. Both eye identities must still match.
inline bool repeatNativeFg(bool context, bool guides, bool fresh,
                           bool leftReleased, bool rightReleased,
                           bool leftUnchanged, bool rightUnchanged,
                           bool guidesPublished) {
    return context && guides && fresh && leftReleased && rightReleased &&
        leftUnchanged && rightUnchanged && guidesPublished;
}
inline bool nativePace(bool hostFg, bool fresh, bool native, bool afw, bool flat) {
    return hostFg && fresh && native && !afw && !flat;
}
// The camera may consume a newer host packet than the tick-start wait saw.
// That packet is already spent; allowing it to start the next tick overruns
// the consumer. Never move backwards for an older reused tracking sample.
inline uint32_t nativeConsumedTicket(uint32_t waited,uint32_t rendered,bool eligible) {
    return eligible && !(rendered&1u) && int32_t(rendered-waited)>0 ? rendered : waited;
}
inline bool nativeFg(bool requested, bool native, bool afw, bool flat, bool fresh) {
    return requested && native && !afw && !flat && fresh;
}
// No acquired eye means no replacement color was submitted. Keep the last
// complete guide history through that transient; a partial/new unguided image
// must still retire it so a recycled output cannot pick stale guides.
inline bool retireGuides(bool context, bool fresh, bool guides, bool left, bool right) {
    return !context || !fresh || ((left || right) && (!left || !right || !guides));
}
inline bool flatFallback(bool packetMatches, bool packetValid, bool packetFlat, bool referenceValid, bool flatContext) {
    return (!packetMatches || (!packetValid && !packetFlat)) && (!referenceValid || flatContext);
}
inline void coverageTangents(float &horizontal, float &vertical, const float *a, const float *b, float marginDeg) {
    for (const float *f : {a, b}) for (int k = 0; k < 4; ++k) {
        if (!std::isfinite(f[k]) || std::fabs(f[k]) > 1.55f) return;
    }
    for (const float *f : {a, b}) for (int k = 0; k < 4; ++k) {
        float &extent = k < 2 ? horizontal : vertical;
        extent = std::fmax(extent, std::tan(std::fmin(1.45f, std::fabs(f[k]) + marginDeg * 0.01745329252f)));
    }
}
inline float coverageFov(float original, const float *a, const float *b, float aspect, float marginDeg) {
    if (!a || !b || !std::isfinite(aspect) || aspect < 0.2f || aspect > 5.0f) return original;
    float horizontal = 0, vertical = 0;
    const float margin = marginDeg * 0.01745329252f;
    for (const float *f : {a, b}) for (int k = 0; k < 4; ++k) {
        if (!std::isfinite(f[k]) || std::fabs(f[k]) > 1.55f) return original;
        float angle = std::fmin(1.45f, std::fabs(f[k]) + margin);
        float &extent = k < 2 ? horizontal : vertical;
        extent = std::fmax(extent, std::tan(angle));
    }
    return std::fmax(original, 2.0f * std::atan(std::fmax(vertical, horizontal / aspect)));
}
inline bool guidesMatch(uint32_t frame, uint32_t depth, uint32_t motion, uint32_t w, uint32_t h, float ms) {
    return frame && frame == depth && frame == motion && w && h && std::isfinite(ms) && ms > 0 && ms < 250;
}
}
