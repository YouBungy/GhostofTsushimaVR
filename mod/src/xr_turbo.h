#pragma once
#include <windows.h>
#include <openxr/openxr.h>
#include <cstdint>

namespace xr_turbo {
// One actual xrWaitFrame result belongs to exactly one following frame, even
// if the session stops or the option becomes ineligible before it is consumed.
struct Ticket {
    XrFrameState state{XR_TYPE_FRAME_STATE};
    XrResult result = XR_ERROR_RUNTIME_FAILURE;
    XrTime waitedAfter{}, target{};
    uint32_t origin{};
    uint64_t publishedUs{};
};
inline bool gameplay(bool focused, bool render, bool worldProjection, bool generation) {
    return focused && render && worldProjection && !generation;
}
inline bool usable(const Ticket& ticket, XrTime previous) {
    return ticket.result == XR_SUCCESS && ticket.state.shouldRender &&
           ticket.state.predictedDisplayTime > previous && ticket.state.predictedDisplayPeriod > 0;
}
inline bool publicationCurrent(const Ticket& ticket, bool focused, bool valid, XrTime target, uint32_t origin) {
    return ticket.publishedUs && focused && valid && ticket.target == target && ticket.origin == origin;
}
class Pipeline {
    using Sample = void (*)(Ticket&, XrTime, void*);
    PTP_WORK work_{};
    Sample sample_{};
    void* context_{};
    Ticket ticket_{};
    XrTime previous_{};
    bool inFlight_{}, ready_{}, suspended_{};
    static void CALLBACK sampleWork(PTP_CALLBACK_INSTANCE, void* context, PTP_WORK) {
        auto& self = *static_cast<Pipeline*>(context);
        self.sample_(self.ticket_, self.previous_, self.context_);
    }
public:
    Pipeline() = default;
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;
    bool open(Sample sample, void* context = nullptr) {
        if (work_) return true;
        sample_ = sample;
        context_ = context;
        work_ = CreateThreadpoolWork(sampleWork, this, nullptr);
        return work_ != nullptr;
    }
    bool start(bool eligible, XrTime previous) {
        if (!eligible || !work_ || inFlight_ || ready_ || suspended_) return false;
        ticket_ = Ticket{};
        previous_ = previous;
        ticket_.waitedAfter = previous;
        inFlight_ = true;
        SubmitThreadpoolWork(work_);
        return true;
    }
    // The calling thread is inside xrEndFrame while the worker runs. It joins
    // before processing events, changing the reference origin or touching input.
    void join() {
        if (!inFlight_) return;
        WaitForThreadpoolWorkCallbacks(work_, FALSE);
        inFlight_ = false;
        ready_ = true;
    }
    const Ticket& pending() const { return ticket_; } // only after join
    bool take(Ticket& out) {
        if (!ready_) return false;
        out = ticket_;
        ready_ = false;
        return true;
    }
    bool suspend() {
        const bool changed = !suspended_;
        suspended_ = true;
        return changed;
    }
    void reset() { join(); ready_ = false; suspended_ = false; }
    void close() {
        reset();
        if (work_) { CloseThreadpoolWork(work_); work_ = nullptr; }
    }
};
inline bool badPrediction(const Ticket& next) {
    return next.result == XR_SUCCESS && (next.state.predictedDisplayTime <= next.waitedAfter ||
                                         next.state.predictedDisplayPeriod <= 0);
}
struct TimingHealth {
    unsigned late{}, noGain{};
    const char* observe(const Ticket& next, uint64_t beginUs, uint64_t endUs, uint64_t joinedUs) {
        if (!next.publishedUs) { late = noGain = 0; return nullptr; }
        const uint64_t periodUs = uint64_t(next.state.predictedDisplayPeriod) / 1000;
        late = periodUs && joinedUs - endUs > periodUs / 2 &&
               joinedUs - beginUs > periodUs + periodUs / 2 ? late + 1 : 0;
        noGain = next.publishedUs >= endUs ? noGain + 1 : 0;
        if (late >= 3) return "repeated late waits";
        if (noGain >= 120) return "no earlier game pose over 120 consecutive attempts";
        return nullptr;
    }
};
// A PiOpenXR interlock can take about 250 ms. Retire the completed frame,
// then return to ordinary timing for this session after even one such stall.
inline bool failed(const Ticket& next, XrResult end, XrTime previous, uint64_t workerUs) {
    return end != XR_SUCCESS || next.result != XR_SUCCESS ||
           next.state.predictedDisplayTime <= previous || next.state.predictedDisplayPeriod <= 0 ||
           workerUs > 100000u;
}
}
