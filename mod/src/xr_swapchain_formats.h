#pragma once
#include <openxr/openxr.h>
#include <cstdint>
#include <vector>

namespace xr_swapchain_formats {
// A count may grow between the two enumeration calls. Never consume a failed
// call's output or treat the returned required count as the allocated capacity.
// Bound retries/allocation for a broken runtime without truncating its list.
template<class Enumerate>
XrResult read(Enumerate enumerate, std::vector<int64_t>& formats) {
    formats.clear();
    for (unsigned attempt = 0; attempt != 3; ++attempt) {
        uint32_t count = 0;
        XrResult result = enumerate(0, &count, nullptr);
        if (result != XR_SUCCESS) return result;
        if (count > 4096) return XR_ERROR_LIMIT_REACHED;
        if (!count) return XR_SUCCESS;
        std::vector<int64_t> pending(count);
        uint32_t written = 0;
        result = enumerate(count, &written, pending.data());
        if (result == XR_ERROR_SIZE_INSUFFICIENT) continue;
        if (result != XR_SUCCESS) return result;
        if (written > pending.size()) return XR_ERROR_RUNTIME_FAILURE;
        pending.resize(written);
        formats.swap(pending);
        return XR_SUCCESS;
    }
    return XR_ERROR_SIZE_INSUFFICIENT;
}
}
