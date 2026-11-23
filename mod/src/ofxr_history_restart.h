#pragma once
#include <cstdint>

// OFXR v994 Full FidelityFX notices a projection-space change before synthesis,
// but notices guide.reset only after attempting a pair. The latter is reported
// as GPU busy and discards the current real frame as a future anchor. Two LOCAL
// spaces with the SAME identity offset let the host announce an actual guide
// reset early, without moving the camera, changing pixels or disabling FG.
// This state chooses the space only; all guide validation/reset flags survive.
// Native DLSS-G uses a different reset path and must not enable this workaround.
namespace ofxr_history_restart {
struct Plan { uint32_t frame = 0; unsigned space = 0; bool valid = false, enabled = false; uint64_t revision = 0; };
struct State {
    uint32_t accepted[2] = {}, presented = 0;
    bool reset[2] = {}, havePresented = false;
    unsigned space = 0;
    uint64_t revision = 1, presentedRevision = 0;
    void clearInputs() { accepted[0] = accepted[1] = 0; reset[0] = reset[1] = false; ++revision; }
    void published(unsigned eye, uint32_t frame, bool restart) {
        if (eye < 2) { accepted[eye] = frame; reset[eye] = restart; }
    }
    Plan plan(bool eligible, uint32_t left, uint32_t right) const {
        if (!eligible) return {};
        if (!left || left != right || accepted[0] != left || accepted[1] != right)
            return {0, space, false, true, revision}; // unavailable guides cannot flip a held view
        const bool restart = havePresented && (left != presented || revision != presentedRevision) && (reset[0] || reset[1]);
        return {left, restart ? space ^ 1u : space, true, true, revision};
    }
    void submitted(const Plan& p, bool success) {
        if (!success) return;
        // Non-guided/theatre frames use the original LOCAL space. Remember
        // that actual submission too: after a short menu/cutscene, toggling
        // an older guided space could otherwise select the SAME handle the
        // provider just saw, missing the intended early reset boundary.
        space = p.enabled ? p.space : 0;
        if (p.valid) { presented = p.frame; presentedRevision = p.revision; havePresented = true; }
    }
};
}
