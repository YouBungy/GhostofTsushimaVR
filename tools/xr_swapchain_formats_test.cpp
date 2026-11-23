#include "../mod/src/xr_swapchain_formats.h"
#include <algorithm>
#include <cassert>
#include <cstdio>

int main() {
    std::vector<int64_t> out{999};
    std::vector<int64_t> advertised;
    for (int i = 0; i != 101; ++i) advertised.push_back(1000 + i);
    int calls = 0;
    auto stable = [&](uint32_t cap, uint32_t* count, int64_t* data) -> XrResult {
        ++calls; *count = (uint32_t)advertised.size();
        if (!cap) return XR_SUCCESS;
        if (cap < advertised.size()) return XR_ERROR_SIZE_INSUFFICIENT;
        std::copy(advertised.begin(), advertised.end(), data); return XR_SUCCESS;
    };
    assert(xr_swapchain_formats::read(stable, out) == XR_SUCCESS);
    assert(out == advertised && out[80] == 1080 && calls == 2); // no 64-format truncation
    advertised = {29, 87, 40}; calls = 0; // ordinary runtime order remains exact
    assert(xr_swapchain_formats::read(stable, out) == XR_SUCCESS && out == advertised);

    calls = 0;
    auto growth = [&](uint32_t cap, uint32_t* count, int64_t* data) -> XrResult {
        ++calls; *count = calls == 1 ? 1 : 3;
        if (!cap) return XR_SUCCESS;
        if (calls == 2) { data[0] = 999; return XR_ERROR_SIZE_INSUFFICIENT; }
        assert(cap == 3); data[0] = 29; data[1] = 87; data[2] = 40; return XR_SUCCESS;
    };
    assert(xr_swapchain_formats::read(growth, out) == XR_SUCCESS && out == advertised && calls == 4);
    auto shrink = [&](uint32_t cap, uint32_t* count, int64_t* data) -> XrResult {
        *count = cap ? 1 : 3;
        if (cap) { data[0] = 29; data[1] = 999; data[2] = 999; }
        return XR_SUCCESS;
    };
    assert(xr_swapchain_formats::read(shrink, out) == XR_SUCCESS && out == std::vector<int64_t>{29});
    auto fillFailure = [&](uint32_t cap, uint32_t* count, int64_t* data) -> XrResult {
        *count = 2;
        if (cap) { data[0] = 999; return XR_ERROR_RUNTIME_FAILURE; }
        return XR_SUCCESS;
    };
    assert(xr_swapchain_formats::read(fillFailure, out) == XR_ERROR_RUNTIME_FAILURE && out.empty());
    auto countFailure = [&](uint32_t, uint32_t* count, int64_t*) -> XrResult {
        *count = 100; return XR_ERROR_RUNTIME_FAILURE;
    };
    assert(xr_swapchain_formats::read(countFailure, out) == XR_ERROR_RUNTIME_FAILURE && out.empty());
    auto invalidSuccess = [&](uint32_t cap, uint32_t* count, int64_t*) -> XrResult {
        *count = cap ? 3 : 2; return XR_SUCCESS;
    };
    assert(xr_swapchain_formats::read(invalidSuccess, out) == XR_ERROR_RUNTIME_FAILURE && out.empty());
    calls = 0;
    auto unstable = [&](uint32_t cap, uint32_t* count, int64_t*) -> XrResult {
        ++calls; *count = cap ? 3 : 2; return cap ? XR_ERROR_SIZE_INSUFFICIENT : XR_SUCCESS;
    };
    assert(xr_swapchain_formats::read(unstable, out) == XR_ERROR_SIZE_INSUFFICIENT && out.empty() && calls == 6);
    auto excessive = [](uint32_t, uint32_t* count, int64_t*) -> XrResult { *count = UINT32_MAX; return XR_SUCCESS; };
    assert(xr_swapchain_formats::read(excessive, out) == XR_ERROR_LIMIT_REACHED && out.empty());
    auto zero = [](uint32_t, uint32_t* count, int64_t*) -> XrResult { *count = 0; return XR_SUCCESS; };
    assert(xr_swapchain_formats::read(zero, out) == XR_SUCCESS && out.empty());
    std::puts("OpenXR formats: PASS (>64, exact advertised order, growth/shrink, failures, invalid counts, bounded retry)");
}
