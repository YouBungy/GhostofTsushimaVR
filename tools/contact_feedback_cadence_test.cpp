#include "../mod/src/contact_feedback.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace contact_feedback;

static uint64_t sampleTime(unsigned index, unsigned hz) {
    constexpr uint64_t second = 1000000000ULL;
    if (hz) return (uint64_t(index) * second + hz / 2) / hz;
    constexpr uint64_t intervals[] = {6944444, 11111111, 27777778, 8333333, 13888889, 41666667, 10416667};
    constexpr uint64_t count = sizeof(intervals) / sizeof(*intervals);
    uint64_t cycle = 0, partial = 0;
    for (unsigned i = 0; i < count; ++i) {
        cycle += intervals[i];
        if (i < index % count) partial += intervals[i];
    }
    return (index / count) * cycle + partial;
}

static void replayContact(unsigned hz, contact_material::Kind material, bool palm) {
    BatchGate motor;
    unsigned strikes = 0, sounds = 0, slidingSamples = 0;
    constexpr float dragSpeed = .9f;
    const float fullSlide = scrapeLevel(dragSpeed) * (palm ? .35f : 1.f);
    for (unsigned frame = 0; ; ++frame) {
        const uint64_t ns = sampleTime(frame, hz);
        if (ns > 1300000000) break;
        const bool first = ns >= 100000000 && ns < 750000000;
        const bool second = ns >= 1000000000 && ns < 1200000000;
        const bool dragging = first && ns >= 180000000 && ns < 600000000;
        Contact hit{};
        hit.surface = second ? 19 : (ns < 390000000 ? 5 : 7);
        hit.normal = {1, 0, 0};
        hit.sound = material;
        hit.handImpact = hit.handDrag = palm;
        hit.shownSlide = dragging ? dragSpeed : 0;
        hit.surfaceVelocity = {.2f, 0, 0};
        const float approach = second ? .65f : 1.8f;
        hit.velocity = {.2f - approach, hit.shownSlide, 0};
        const float distance = std::clamp(float(double(ns) * 1e-9 - .18), 0.f, .42f) * dragSpeed;
        hit.position = {2.f, 3.f + distance, -1.f};
        ImpactSound sound;
        const bool live = first || second;
        const auto pulse = motor.stepAt(1000000000ULL + ns, 1, true, true,
                                        live ? &hit : nullptr, live ? 1u : 0u, 1, &sound);
        if (pulse.milliseconds) {
            ++strikes;
            const auto expected = impact(approach, palm ? .5f : 1.f);
            assert(pulse.milliseconds == expected.milliseconds && std::fabs(pulse.amplitude - expected.amplitude) < 1e-6f);
        }
        if (sound.surface) {
            ++sounds;
            assert(sound.surface == hit.surface && sound.material == material && sound.hand == palm);
            assert(std::fabs(sound.speed - approach) < 1e-6f);
            assert(sound.position.x == hit.position.x && sound.position.y == hit.position.y && sound.position.z == hit.position.z);
        }
        if (ns >= 470000000 && ns < 590000000) {
            assert(motor.scrape > .96f * fullSlide && motor.scrape <= 1.001f * fullSlide);
            ++slidingSamples;
        }
        if (!dragging) assert(motor.scrape == 0);
        const float previousSlide = motor.scrape;
        const auto repeat = motor.stepAt(1000000000ULL + ns, 1, true, true,
                                         live ? &hit : nullptr, live ? 1u : 0u, 1, &sound);
        assert(!repeat.milliseconds && !sound.surface && motor.scrape == previousSlide);
    }
    assert(strikes == 2 && sounds == 2 && slidingSamples > 0);
}

int main() {
    // Zero selects a jittered schedule. Positive rates use the exact cumulative nanosecond clock.
    for (unsigned hz = 0; hz <= 240; ++hz) {
        if (hz > 0 && hz < 30) continue;
        for (unsigned id = 1; id <= contact_material::materialCount; ++id) {
            const auto surface = static_cast<contact_material::Kind>(id);
            replayContact(hz, surface, false);
            replayContact(hz, surface, true);
        }
    }
    std::puts("collision feedback: 30 through 240 Hz and variable cadence, hand and steel, all materials, visible drag, impact location and stereo repeats passed");
}
