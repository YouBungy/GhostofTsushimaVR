// GoTVR 0.22.226 / host: when the game's own full-screen damage / low-health / heal overlay may be on the HUD image.
// Owner, 2026-11-12: "I kept getting the in-game damage/heal UI on the screen space UI - I said I didn't want this and that was
// the whole point of building the VR UI vignette". His session: the duel at 1.0 health and at 7 % - the DLL logged "the game's
// low-health edge darkening" on the HUD image twice - while the host keyed the game's overlay out for 1.5 s after a hit only
// (fx::hurtNow). The low-health darkening stays for as long as the health is low, and a heal draws its own flash; both were shown
// on the room panel. The key (xrkey.h) now runs for all three: after a hit, after a heal, and while the health is low.
#pragma once
#include <cstdint>
namespace hud_overlay {
struct Cfg { uint32_t hitMs = 1500, healMs = 2500, lowTailMs = 3000; float lowFrac = 0.45f, stepHp = 0.5f; };
struct State { float lastHp = -1.0f; uint64_t hitAt = 0, healAt = 0, lowAt = 0; };
enum : uint32_t { Hit = 1u, Heal = 2u, Low = 4u };
// one vitals sample; returns what this sample showed (Hit: the health dropped, Heal: it rose, Low: it is low now)
inline uint32_t step(State &s, bool ok, float hp, float hpMax, uint64_t now, const Cfg &c = Cfg()) {
    if (!ok || !(hpMax > 0.0f)) { s.lastHp = -1.0f; return 0; }   // no vitals (a load, the menu): the next sample is no hit / heal
    uint32_t r = 0;
    if (s.lastHp >= 0.0f && hp < s.lastHp - c.stepHp) { s.hitAt = now; r |= Hit; }
    else if (s.lastHp >= 0.0f && hp > s.lastHp + c.stepHp) { s.healAt = now; r |= Heal; }
    if (hp / hpMax < c.lowFrac) { s.lowAt = now; r |= Low; }
    s.lastHp = hp; return r;
}
inline bool within(uint64_t now, uint64_t at, uint32_t ms) { return at && now >= at && now - at < ms; }
// the game's overlay may be up: key it out of the HUD image
inline bool active(const State &s, uint64_t now, const Cfg &c = Cfg()) { return within(now, s.hitAt, c.hitMs) || within(now, s.healAt, c.healMs) || within(now, s.lowAt, c.lowTailMs); }
} // namespace hud_overlay
