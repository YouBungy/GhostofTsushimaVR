#pragma once
// 30 Nov (testers, through the owner: "Make it so Y works to switch stances (only when R2 is held); I know we silence Y in game, but if R2 is held to
// bring up HUD (not for an interaction), let Y switch stances"). The game switches stances with R2 held and a face button: A Stone, B Water, Y Wind,
// X Moon. In VR the right trigger is R2 and the right hand's A / B are the game's A / B, so Stone and Water could be chosen; the left Y is silent in
// play (it sent the game's quick attack) and nothing ever sent the game's Y, so Wind could not be chosen - the testers' and the owner's logs hold
// switches to Stone and Water only.
// The rule: a left Y press that BEGINS while R2 is held is the game's Y, from the press to its release or R2's, whichever comes first. Not when that
// pull of R2 began while the game offered something to use (a prompt on a thing or a person in the world, or Jin already using something): that pull
// is for the interaction, to its release. Never without R2 - the game's Y alone is its heavy attack.
// 30 Nov 11:30 (owner: "I want X to work as well for stance switching. BUT MAKE SURE THAT DOESNT BREAK ANY NORMAL INTERACTIONS FOR EITHER X OR Y"): the
// same rule, one State per button, for the left X = the game's X (Moon). A press the rule took is `taken` until that button is let go, also after R2
// is released first: it must never fall through to the button's usual job (the item wheel / heal on X, the quiet Y) as a fresh press. Everything the
// rule does not take is untouched: X pressed before R2 (the wheel, then the trigger), X / Y with no R2, with an assassination offered, in Jin's mode 7,
// with a game prompt within reach at the pull, the bow up, a throwable held, a menu, Jin down, the katana in your hand.
namespace stance_switch_y {
struct State { bool r2Was = false, r2ForUse = false, yWas = false, held = false, taken = false; };
struct Out { bool y = false; bool began = false; bool refused = false; bool taken = false; /* this press is the rule's: hide the button from everything else */ };
// r2: the right trigger is held as the game's R2. y: the left Y is down. useNow: the game offers an interaction / Jin uses something now.
// blocked: Y is not the stance button now (a menu or cutscene, the bow up, a throwable held, an assassination offered, a held move).
inline Out step(State &s, bool r2, bool y, bool useNow, bool blocked) {
    Out o;
    if (r2 && !s.r2Was) s.r2ForUse = useNow;
    if (!r2) s.r2ForUse = false;
    const bool edge = y && !s.yWas;
    if (!y) s.taken = false;
    if (!y || !r2 || blocked) s.held = false;
    else if (edge) { if (s.r2ForUse) o.refused = true; else { s.held = true; s.taken = true; o.began = true; } }
    s.r2Was = r2; s.yWas = y; o.y = s.held; o.taken = s.taken; return o;
}
// 30 Nov 13:16 (owner, a tester's report - "When you get the Moon stance and Wind stance ... it'll pop up a tutorial asking you to switch to the last two
// stances, but if that happens, you won't be able to control it and it'll get stuck there": "our no switching with katana out might not work - we need
// to allow it ONLY if a tutorial is also up"). With the katana in the hand the block mask holds R2, X and Y off (0.18.29 / 0.18.36 / 0.18.61: the
// trigger under your index finger and the game's attack buttons), and a trigger pulled with the grip closed is a fist that sends nothing (0.18.74) -
// so a tutorial that stops the game until a stance is picked could not be answered without sheathing first.
// A tutorial that is up = a FROZEN SCENE: the game's own clock standing still in first-person play (prologue_targeting_game, vrin::frozenSceneAt -
// the signal the kunai's introduction uses; the testers' logs show it as time-scale reason 21 at 0). Only then, and only for the katana's own block:
//   tutorialOpen  the block mask does not stop the stance buttons, and R2 is not held off
//   tutorialR2    the right trigger past 0.6 IS the game's R2 although the hand holds the katana (not with the hand at your head)
// Everything else the block mask holds off stays off (L2, the plain X / Y, Back, Up). Outside a frozen scene nothing changes.
inline bool tutorialOpen(bool on, bool katanaBlock, bool frozenScene) { return on && katanaBlock && frozenScene; }
inline bool tutorialR2(bool open, float trigger, bool atHead) { return open && trigger > 0.6f && !atHead; }
}
