#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

namespace environment_region {
// The game's fallback environment index is shared between views. Only its
// observer changes. Probe bounds, visibility and projection remain per eye.
struct Observer {
    std::uintptr_t camera{};
    std::uint32_t frame{}, epoch{};
    float eye[3]{}, head[3]{};

    static Observer capture(std::uintptr_t camera, std::uint32_t frame, std::uint32_t epoch,
                            const float* eye, const float* head, float unitsPerMetre) {
        Observer value{};
        if (!camera || !eye || !head || !std::isfinite(unitsPerMetre) || unitsPerMetre <= 0) return value;
        float distance2 = 0;
        for (int i=0; i<3; ++i) {
            if (!std::isfinite(eye[i]) || !std::isfinite(head[i])) return value;
            const float delta = head[i] - eye[i];
            distance2 += delta*delta;
        }
        const float maxOffset = 0.12f * unitsPerMetre;
        if (distance2 > maxOffset*maxOffset) return value;
        value.camera=camera; value.frame=frame; value.epoch=epoch;
        std::memcpy(value.eye,eye,sizeof value.eye);
        std::memcpy(value.head,head,sizeof value.head);
        return value;
    }

    bool select(std::uintptr_t owner, std::uint32_t currentFrame, std::uint32_t currentEpoch,
                const float* nativePosition, float* position) const {
        if (!owner || camera != owner || frame != currentFrame || epoch != currentEpoch ||
            !nativePosition || !position || std::memcmp(nativePosition,eye,sizeof eye)) return false;
        std::memcpy(position,head,sizeof head);
        std::memcpy(position+3,nativePosition+3,sizeof(float));
        return true;
    }
};
}
