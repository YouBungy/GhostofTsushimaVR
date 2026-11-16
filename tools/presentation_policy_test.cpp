#include "../mod/src/presentation_policy.h"
#include <cstdio>

using namespace presentation;

int main() {
    struct Step { const char *name; Inputs inputs; Decision expected; };
    const Step steps[] = {
        {"gameplay", {}, {Hud, false, false}},
        {"transient fade", {false, false, false, false, false, true}, {Cinema, false, false}},
        {"verified scene", {false, false, false, true, false, false}, {Cinema, true, true}},
        {"scripted first person", {false, false, false, true, true, false}, {Hud, false, false}},
        {"death with scene and fade", {false, false, true, true, false, true}, {Hud, false, true}},
        {"revived", {}, {Hud, false, false}},
        {"manual third person", {false, false, true, false, false, false}, {Hud, false, true}},
        {"title overrides gameplay", {false, true, true, true, true, true}, {Title, false, true}},
        {"flat overrides title", {true, true, true, true, true, true}, {Flat, false, true}},
        {"reload into gameplay", {}, {Hud, false, false}},
    };
    for (const Step &step : steps) {
        const auto out = decide(step.inputs);
        if (out.mode != step.expected.mode || out.cutsceneCamera != step.expected.cutsceneCamera
            || out.suppressCutouts != step.expected.suppressCutouts) {
            std::fprintf(stderr, "Presentation failed at %s\n", step.name);
            return 1;
        }
    }
    int modes[4]{}, sceneOwners = 0, suppressed = 0;
    for (unsigned bits = 0; bits < 64; ++bits) {
        const Inputs in{bool(bits & 1), bool(bits & 2), bool(bits & 4),
                        bool(bits & 8), bool(bits & 16), bool(bits & 32)};
        const auto out = decide(in);
        ++modes[out.mode];
        sceneOwners += out.cutsceneCamera;
        suppressed += out.suppressCutouts;
        if (out.cutsceneCamera && (!in.cutsceneTag || out.mode != Cinema || !out.suppressCutouts))
            return 2;
    }
    if (modes[Hud] != 11 || modes[Title] != 16 || modes[Cinema] != 5 || modes[Flat] != 32
        || sceneOwners != 2 || suppressed != 58)
        return 3;
    std::puts("Presentation policy passed 64 flag combinations and the transition sequence");
}
