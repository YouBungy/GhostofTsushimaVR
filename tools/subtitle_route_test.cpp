#include "subtitle_route.h"
#include <cstdio>
static int fails = 0; static void check(bool ok, const char *what) { if (!ok) { fails++; std::printf("FAIL: %s\n", what); } }
int main() {
    using namespace subtitle_route;
    // uiFlags: 1 head-locked panel, 2 room panel, 4 HUD image over the whole view, 8 panel not shown
    check(decide(true, 1, 1, 65, true, true, 2) == ToHud, "gameplay, the room panel on show: subtitles go into the HUD image");
    check(decide(true, 1, 3, 65, true, true, 1) == ToHud, "the head-locked panel (hud_follow 0) too");
    check(decide(false, 1, 1, 65, true, true, 2) == Off, "hud_subtitles_on_panel 0: as before");
    check(decide(true, 1, 0, 65, true, true, 2) == NoSubtitles, "no line shown: nothing is touched");
    check(decide(true, 0, 2, 65, true, true, 2) == NoSubtitles, "the manager off: nothing is touched");
    check(decide(true, 1, 1, 64, true, true, 2) == NotPass65, "only the pass the game draws them in");
    check(decide(true, 1, 1, 65, false, true, 2) == NoLayer, "flat screen / theatre / F1: they stay on the flat picture");
    check(decide(true, 1, 1, 65, true, false, 2) == NoImage, "no HUD image this frame: they stay where they were");
    check(decide(true, 1, 1, 65, true, true, 4) == FullView, "the HUD image over the whole view: they stay where they were");
    check(decide(true, 1, 1, 65, true, true, 0) == PanelHidden, "the HUD hidden (gesture) or the game's fade over 0.3: never lost - they stay in the picture");
    check(decide(true, 1, 1, 65, true, true, 2 | 8) == PanelHidden, "the bow up / a throwable (panel not shown): they stay in the picture");
    check(decide(true, 1, 1, 65, true, true, 1 | 8) == PanelHidden, "the same with the head-locked panel");
    for (int i = 0; i < WHY_N; i++) check(name(i)[0] != '?', "every outcome has a name");
    // the wrist health gives way while subtitles are on the HUD panel (owner, 29 Nov)
    check(wristYields(true, true, 1000, 0), "a line is up and the panel takes it: the wrist rectangle is left on the panel");
    check(wristYields(false, true, 1400, 1000), "400 ms after the last line (between two lines of a conversation): still left");
    check(!wristYields(false, true, 1500, 1000), "500 ms after the last line: the wrist health is back");
    check(!wristYields(false, true, 1000, 0), "no subtitles yet: the wrist health as always");
    check(!wristYields(false, false, 1100, 1000), "the panel not on show (bow / throwable / full view / fade): nothing changes");
    check(!wristYields(false, true, 900, 1000), "a clock that went back never holds it");
    std::printf("subtitle_route_test: %d failure(s)\n", fails); return fails ? 1 : 0;
}
