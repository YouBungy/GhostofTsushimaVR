#pragma once
#include <cstdint>

namespace stereo_object_fade {
// Native AFFD20 output rules with a zero temporal step. The owner eye has
// already advanced this object's frame state. Keep per-view cut/visibility
// inputs, but do not advance the shared fade a second time or write its word.
// Differentially checked against the mapped native routine, not a mock.
inline void replay(uint8_t fade, bool cut, char &value, bool preserveValue,
                   char &visible, uint8_t &other) {
    if (cut || fade == 129) fade = visible ? 0 : 126;
    if (value != 0) {
        if (fade == 126) { visible = 0; other = 1; return; }
        visible = 1; other = 0;
        if (preserveValue) return;
        const int v = static_cast<int8_t>(value);
        const int f = static_cast<int8_t>(fade);
        value = static_cast<char>(v < 0 ? (v < -f ? v : -f) : (v > f ? v : f));
        return;
    }
    const int f = static_cast<int8_t>(fade);
    if ((visible && f > 0) || (!visible && f < 126)) {
        if (fade >= 1 && fade <= 125) { visible = 1; other = 1; value = static_cast<char>(fade); }
    }
}
}
