#pragma once
#include "controller_prompts.h"

namespace first_steps_controller_model {
enum Model {
    Generic, Quest2, TouchPlus, TouchPro, Index, Vive, WindowsMR, Reverb, Pico4, Simple,
    RiftTouch, Quest1, TouchPlusV2, Cosmos, Focus3, Pico4Ultra, Neo2, Neo3, Odyssey, GalaxyXR,
    Count
};
enum class Driver { None, Sense, Frame, PimaxCrystal, PimaxSword };

inline Driver driver(const char *profile, const char *controller, vrprompt::Family family) {
    using vrprompt::containsAscii;
    using vrprompt::Family;
    if (vrprompt::isSense(controller) || vrprompt::isSense(profile) || family == Family::Sense) return Driver::Sense;
    if (containsAscii(profile, "frame_controller") || containsAscii(controller,"frame controller") || family == Family::Frame)
        return Driver::Frame;
    if (containsAscii(controller, "pimax") || family == Family::Pimax) {
        if (containsAscii(controller, "sword")) return Driver::PimaxSword;
        return Driver::PimaxCrystal;
    }
    return Driver::None;
}

// Prefer what this particular hand identifies, including emulated interaction profiles.
inline Model choose(const char *profile, const char *controller, vrprompt::Family family, const char *system=nullptr) {
    using vrprompt::containsAscii;
    using vrprompt::Family;
    const auto has = [&](const char *word) {
        return containsAscii(controller,word) || containsAscii(profile,word);
    };
    if (driver(profile, controller, family) != Driver::None) return Generic;
    if (has("index controller") || has("knuckles") || has("index_controller")) return Index;
    if (has("cosmos")) return Cosmos;
    if (has("focus 3") || has("focus3") || has("focus_3")) return Focus3;
    if (has("galaxy xr") || has("galaxyxr")) return GalaxyXR;
    if (has("odyssey")) return Odyssey;
    if (has("reverb") || has("/hp/")) return Reverb;
    if (has("pico 4 ultra") || has("pico4u") || has("pico_4_ultra")) return Pico4Ultra;
    if (has("neo3") || has("neo 3")) return Neo3;
    if (has("neo2") || has("neo 2")) return Neo2;
    if (has("pico4") || has("pico 4")) return Pico4;
    if (has("touch plus v2") || has("touch_plus_v2") || has("touch-plus-v2")) return TouchPlusV2;
    if (has("touch pro") || has("touch_pro") || has("touch_controller_pro") || has("quest pro")) return TouchPro;
    if (has("touch-plus") || has("touch plus") || has("touch_plus") || has("touch_controller_plus") || has("quest 3") || has("quest_3") || has("quest3")) return TouchPlus;
    if (has("quest 2") || has("quest_2") || has("touch v3") || has("touch-v3") || has("quest2")) return Quest2;
    if (has("rift s") || has("quest 1") || has("touch v2") || has("touch-v2")) return Quest1;
    if (has("rift cv1") || has("rift touch") || has("touch cv1")) return RiftTouch;
    switch (family) {
    case Family::Index: return Index;
    case Family::Vive: return Vive;
    case Family::Wmr: return WindowsMR;
    case Family::Reverb: return Reverb;
    case Family::Pico: return Pico4;
    case Family::Simple: return Simple;
    case Family::Touch:
        // Some runtimes expose only the legacy Touch alias. Prefer the matched headset's factory pair
        // only after checking the actual hand above. A Beyond or other mixed setup stays generic.
        if (containsAscii(system, "quest pro")) return TouchPro;
        if (containsAscii(system, "quest 3") || containsAscii(system,"quest3")) return TouchPlus;
        if (containsAscii(system, "quest 2") || containsAscii(system,"quest2")) return Quest2;
        if (containsAscii(system, "rift s") || containsAscii(system, "quest 1") ||
            (system && std::strcmp(system,"Oculus Quest")==0)) return Quest1;
        if (containsAscii(system, "rift cv1") || (system && std::strcmp(system,"Oculus Rift")==0)) return RiftTouch;
        return Generic;
    default: return Generic;
    }
}
} // namespace first_steps_controller_model
