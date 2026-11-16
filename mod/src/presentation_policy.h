#pragma once

namespace presentation {
enum Mode { Hud, Title, Cinema, Flat };

// Camera ownership and HUD overlays have separate producers. Only a verified
// native scene tag can give the game a scripted cutscene camera.
struct Inputs {
    bool flat, title, gameplayThird, cutsceneTag, scriptedFirst, transientFullHud;
};

struct Decision {
    Mode mode;
    bool cutsceneCamera, suppressCutouts;
};

constexpr Decision decide(Inputs in) {
    if (in.flat) return {Flat, false, true};
    if (in.title) return {Title, false, true};
    if (in.gameplayThird) return {Hud, false, true};
    if (in.cutsceneTag && !in.scriptedFirst) return {Cinema, true, true};
    return {in.transientFullHud ? Cinema : Hud, false, false};
}
}
