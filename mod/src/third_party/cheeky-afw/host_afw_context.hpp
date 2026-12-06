#pragma once
#include "host_afw_api.hpp"
#include "afw_compatibility.hpp"
#include <atomic>
namespace cheeky::foveated_dlss {
inline std::atomic<uint64_t> host_afw_attachment{0};
inline std::atomic<uint64_t> host_afw_begins{0},host_afw_matches{0},host_afw_native_begins{0},host_afw_centered{0};
inline std::atomic<uint64_t> host_afw_auto_motion{0};
struct HostAfwContext {
    CheekyHostAfwV1 input{};
    AfwStereoProjection projection{};
    uint64_t token=0, attachment=0, started=0;
    bool evaluating=false;
};
inline thread_local HostAfwContext host_afw;
inline thread_local uint64_t host_afw_serial=0;
inline uint64_t begin_host_afw(const CheekyHostAfwV1 *input, uint64_t attachment, uint64_t now) {
    if(host_afw.token || !input || input->size!=sizeof(*input) || input->version!=1 || (input->flags != 0u &&
       input->flags != CHEEKY_HOST_AFW_NATIVE_STEREO &&
       input->flags != (CHEEKY_HOST_AFW_NATIVE_STEREO | CHEEKY_HOST_AFW_PACK_CENTER_MOTION)) ||
       input->eye>1 || !input->epoch || !attachment || !input->command || !input->handle || !input->parameters)return 0;
    AfwProjectionCache cache;
    cache.publish(input->projection,input->width,input->height,true,now);
    auto projection=cache.snapshot(now); if(!projection.valid)return 0;
    projection.generation=input->epoch;
    if(++host_afw_serial==0)++host_afw_serial;
    host_afw_attachment.store(attachment);
    ++host_afw_begins;
    if(input->flags & CHEEKY_HOST_AFW_NATIVE_STEREO)++host_afw_native_begins;
    host_afw={*input,projection,host_afw_serial,attachment,now,false}; return host_afw.token;
}
inline void end_host_afw(uint64_t token) { if(token && host_afw.token==token)host_afw={}; }
// Native stereo: the host draws both eyes; nothing is warped, so AFW coverage must not widen the fovea.
inline bool host_afw_warping() noexcept { return host_afw.evaluating && !(host_afw.input.flags & CHEEKY_HOST_AFW_NATIVE_STEREO); }
// The host opted in for Streamline K. Leave an explicitly different
// center preset alone and never affect the separate peripheral evaluation.
inline bool host_pack_center_motion(uint32_t feature, bool low_res, uint32_t preset,
        uint32_t game_hint, uint32_t base_x, uint32_t base_y, uint32_t width,
        uint32_t height, uint32_t source_width, uint32_t source_height) noexcept {
    return host_afw.evaluating && host_afw.input.flags ==
               (CHEEKY_HOST_AFW_NATIVE_STEREO | CHEEKY_HOST_AFW_PACK_CENTER_MOTION) &&
           feature == 1u && low_res && (preset == 11u || (!preset && (!game_hint || game_hint == 11u))) &&
           (base_x || base_y) && width && height &&
           (width < source_width || height < source_height);
}
struct HostAfwEvaluationScope {
    bool previous=host_afw.evaluating;
    HostAfwEvaluationScope(const void *command,const void *handle,const void *parameters,uint64_t now) {
        host_afw.evaluating=host_afw.token && host_afw.attachment==host_afw_attachment.load() && now>=host_afw.started && now-host_afw.started<=250 &&
            command==host_afw.input.command && handle==host_afw.input.handle && parameters==host_afw.input.parameters;
        if(host_afw.evaluating)++host_afw_matches;
    }
    ~HostAfwEvaluationScope() { host_afw.evaluating=previous; }
};
}
