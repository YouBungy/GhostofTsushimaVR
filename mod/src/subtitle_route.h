// 29 Nov (owner: "subtitles need to display on the smaller world-space HUD, as right now, they are too big to see"; "THE SUBTITLES ARE ALWAYS
// BROKEN NOT JUST IN INVESTIGATE"; "ITS NOT JUST DURING CUTSCENES SUBTITLES DURING GAMEPLAY HAVE THE SAME EFFECT").
// The game does not draw its subtitles with the HUD. The pass table (0x141211030 + pass * 0x20: pre, setup, ..., post) has them in pass 65's
// POST callback 0x609B30, after the full-screen fade of the PRE callback 0x610460. It calls the subtitle manager's draw 0xA8C6C0 (manager
// 0x1418057B0: [+0] 1 = on, [+0x1C8] lines shown; one 0xA8C2B0 a line: the optional backdrop at once through 0x7E9FB0, the TEXT only queued
// by 0x5AC7F0) and then the text queue's draw 0x5A7CB0 (queue 0x141F3E490), which is where the text reaches the context.
// The mod hands the target back to the game's own picture for that fade (hP65), so the subtitles went into each eye's whole picture - laid
// out for a monitor over a 100 degree view - in every mode, and never onto the HUD panel.
// That whole post callback is now sent into the HUD image, like the HUD passes' draws, whenever the HUD panel is on show for that frame. When it is not
// (a full-view cutscene picture, the panel hidden for the bow / a throwable / by the gesture, the game's fade over 0.3) the subtitles stay
// where they were, so they are never lost.
#pragma once
#include <cstdint>
namespace subtitle_route {
enum Why { ToHud = 0, Off, NoSubtitles, NotPass65, NoLayer, NoImage, FullView, PanelHidden, WHY_N };
// uiFlags as gotvr_shared.h: 1 head-locked panel, 2 room panel, 4 the HUD image over the whole view, 8 the panel itself not shown
inline Why decide(bool on, int managerOn, int lines, int pass, bool layerOn, bool haveImage, uint32_t uiFlags) {
    if (!on) return Off;
    if (managerOn != 1 || lines <= 0) return NoSubtitles;
    if (pass != 65) return NotPass65;
    if (!layerOn) return NoLayer;
    if (!haveImage) return NoImage;
    if (uiFlags & 4u) return FullView;
    if (!(uiFlags & 3u) || (uiFlags & 8u)) return PanelHidden;
    return ToHud;
}
// Owner, 29 Nov: "Can you tell if subtitles are on screen and just not display the wrist health/cut it out from the hud??" - a long line reaches
// the wrist HUD's rectangle (bottom left of the HUD image), which the host cuts out of the panel and shows on the forearm. While subtitles go
// into the HUD image the frame's flags carry GV_UI_SUBS and the host leaves that rectangle on the panel. Held 500 ms after the last line, so
// the wrist health does not flicker between two lines of a conversation.
inline bool wristYields(bool toHudNow, bool panelShown, uint64_t nowMs, uint64_t lastToHudMs) {
    return panelShown && (toHudNow || (lastToHudMs && nowMs >= lastToHudMs && nowMs - lastToHudMs < 500));
}
inline const char *name(int w) {
    static const char *n[WHY_N] = {"on the HUD panel", "switched off", "none", "another pass", "HUD layer off (flat screen / F1)", "no HUD image this frame",
                                   "full-view cutscene picture", "HUD panel hidden (bow / throwable / gesture / fade)"};
    return w >= 0 && w < WHY_N ? n[w] : "?";
}
}
