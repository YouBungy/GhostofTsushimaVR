# Same-frame test session (GoTVR 0.22.16) - 2026-10-26

Goal: find what the right eye's render changes that breaks LOD blending (and the light flicker), and check whether per-eye temporal history fixes the same-frame ghosting.

The reasoning is in SAME_FRAME_LOD_RESEARCH.md: the playbook's ch14 / ch17 / ch19, and the God of War mod.

**Start:** same-frame, the default. Leave the INI as it is (history preset 7, xr_depth_layer=1). Go somewhere with trees and rocks at mid distance, ideally the LOD border spot you used before.

## Test 1 - memory capture: same-frame vs alternate-eye (about 5 min)

**Why.** It finds the state the right eye's render changes that the next frame reads (playbook ch14: "state advanced by a pass now run twice"; ch17 BN-SFX-001).

1. Sheathe the katana and walk slowly forward in a straight line, so LOD changes are happening while it captures.
2. Press **Ctrl+Alt+Home**.
   - The game freezes several times, maybe a few seconds each.
   - Keep the same slow walk between freezes, and wait for **three rising beeps**.
3. Press **Ctrl+Alt+F12 twice**. You'll hear a low tone (alternate-eye).
4. Walk back to the same start point and do the **same slow walk** again. Press **Ctrl+Alt+Home** and wait for three rising beeps.
5. Press **Ctrl+Alt+F12 once** to go back to same-frame (2 beeps).

Files written: GoTVR\hdiff_sf.txt and GoTVR\hdiff_aer.txt. I pull them; nothing to send.

## Test LOD-X - 0.22.16 LOD experiments (about 5 min)

Same-frame, preset 7, at the trees from your video. Walk back and forth across a swap distance so a tree swaps several times.

1. Experiment 0 (normal): watch a swap with each eye closed in turn. Baseline.
2. Press **Ctrl+Alt+Insert** (2 beeps): experiment 1, the right render uses the left render's fade step. Do the swaps fade now?
3. Press **Ctrl+Alt+Insert** again (3 beeps): experiment 2, DIAGNOSTIC. The RIGHT eye has no trees / rocks. Close the right eye and watch the LEFT eye's swaps: do they fade now?
4. Press **Ctrl+Alt+Insert** again (1 beep): back to normal.
5. Optional: Ctrl+Alt+F12 twice for alternate-eye, walk the same line for 20 s (PROXY/s compares the modes), then Ctrl+Alt+F12 once to return.

Report, for 0 / 1 / 2: does a swap fade or pop (in the left eye for 2)?

## Test 0 - 0.22.14 LOD swap (about 2 min)

Same-frame, preset 7. Walk toward the trees you recorded and watch the leaf cards as you pass their swap distance.
- Do they now fade instead of vanishing?
- The log's LODCUT/s line says whether the right render had the camera cut set and whether the fix cleared it. Nothing to note down.

## Test 0b - foveation (0.22.14)

Look at the edges of the view while moving and turning: are the horizontal streaks / blocky smear gone? Also look for the pixelated noise behind moving leaves in presets 8 and 9.

## Test 1b - identical-eyes value capture (0.22.13, about 3 min)

**Why.** With both eyes on the same camera, a second render should change nothing that lasts. Whatever it does change is state advanced twice, the LOD fade's prime suspect. Playbook BN-SFX-001 and ch14 "advances twice".

1. In same-frame (2 beeps), sheathe the katana and walk slowly toward trees and rocks at their swap distance.
2. Press **Ctrl+Alt+End**. Both eyes show the same image (no depth) while it runs.
3. The game freezes several times. Keep the slow walk between freezes and wait for **three rising beeps**.

Files written: GoTVR\hdiff_same.txt and hdiff_words.txt. I pull them.

## Test 2 - per-eye TAA history in same-frame (about 5 min)

**Why.** In same-frame the game's TAA blends the right eye with the left eye of the same frame. But object motion is measured over a whole frame, so anything moving reprojects from the wrong place in the right eye. Giving each eye its own history makes them agree (playbook ch14 STR-015, ch19 "separate history is the requirement"; the God of War mod's per-eye TAA).

Presets 8 and 9 keep preset 7's per-eye culling exactly as it is. Only the TAA history changes.

1. In same-frame, at preset 7: look at your sword and hands swinging close to your face, at a moving enemy or NPC, and at an LOD swap while walking. Keep this as the baseline.
2. Press **F6 once**: preset **8**, shown as 8 white squares (each eye's own TAA history and camera reprojection). Look at the same three things.
3. Press **F6 again**: preset **9**, 9 squares (8 plus each eye's own motion vectors). Look at the same three things.
4. Restart the game afterwards to get back to preset 7. Don't keep pressing F6: presets 1-6 change the culling.

What to look at, from the playbook's TAA notes (ch14, STR-015):
- **near edges**: the sword, your hands, Jin's arms against the background. A ghost here is the other eye's history (parallax).
- **moving things**: enemies, a swinging blade. A ghost here is a whole tick of object motion against the wrong history.
- **brightness**: close one eye, then the other. If one eye is brighter, or the brightness pumps, it's exposure (FAIL-STR-056), and a candidate for the light flicker.

Report, for 7 / 8 / 9:
- pixelated ghosting around moving things: better, same or worse;
- whether LOD swaps blend;
- whether lights flicker, and whether the eyes differ in brightness;
- anything new that broke.

## Test 2b - shadows in presets 8 / 9 (0.22.13)

Same as Test 2: look at the grass shadows (preset 8) and the tree shadows (preset 9). Are they still now?

## Test 3 - the camera turning while you move (about 1 min, any time)

With the katana **sheathed**, run in curves and strafe left and right using the left stick only.

Your view should turn only when you turn your head or use snap / smooth turn, never by itself as Jin runs. (0.22.9, view_hold_moving.)

## Test 4 - optional: DLSS in same-frame

**Why.** The playbook (ch19) says DLSS's friendly mode is both eyes every frame. That's same-frame, and all our earlier DLSS testing was in alternate-eye.

This needs `vr_aa=dlss` in gotvr.ini and a restart. Tell me and I'll change that one line, or change it yourself.

Look at:
- noise and ghosting compared with TAA;
- the shadows;
- the same three things as in Test 2.

## What I read from the log afterwards (nothing to note down)

- HDIFF lines: hash time, pages and pairs.
- TAA/s: with preset 8 / 9, "history restored / saved" must be about 2 per stereo pair, or the per-eye bank didn't run in same-frame.
- MOVE/s: "view held while moving".
- Z0/s.
