#pragma once
#include <dxgiformat.h>
#include <algorithm>
#include <cstdint>
#include <vector>

namespace hud_swapchain {
// Keep a working native path. Otherwise convert the HUD once to a color
// attachment advertised by this OpenXR session. Every candidate has alpha.
inline std::vector<DXGI_FORMAT> candidates(DXGI_FORMAT native, const std::vector<int64_t>& offered) {
    std::vector<DXGI_FORMAT> result;
    auto add = [&](DXGI_FORMAT f) {
        if (std::find(offered.begin(), offered.end(), int64_t(f)) != offered.end() &&
            std::find(result.begin(), result.end(), f) == result.end()) result.push_back(f);
    };
    switch (native) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS: case DXGI_FORMAT_R8G8B8A8_UNORM: case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
        add(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB); add(DXGI_FORMAT_R8G8B8A8_UNORM); break;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS: case DXGI_FORMAT_B8G8R8A8_UNORM: case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
        add(DXGI_FORMAT_B8G8R8A8_UNORM_SRGB); add(DXGI_FORMAT_B8G8R8A8_UNORM); break;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS: case DXGI_FORMAT_R10G10B10A2_UNORM:
        add(DXGI_FORMAT_R10G10B10A2_UNORM); break;
    case DXGI_FORMAT_R16G16B16A16_TYPELESS: case DXGI_FORMAT_R16G16B16A16_FLOAT:
        add(DXGI_FORMAT_R16G16B16A16_FLOAT); break;
    default: return result;
    }
    for (int64_t f : offered)
        if (f == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || f == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB) add(DXGI_FORMAT(f));
    for (int64_t f : offered)
        if (f == DXGI_FORMAT_R16G16B16A16_FLOAT || f == DXGI_FORMAT_R8G8B8A8_UNORM ||
            f == DXGI_FORMAT_B8G8R8A8_UNORM || f == DXGI_FORMAT_R10G10B10A2_UNORM) add(DXGI_FORMAT(f));
    return result;
}
}
