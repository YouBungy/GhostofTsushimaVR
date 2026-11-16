# Flat test session (Claude drives the PC through computer use; the owner launches the game)

**Setup:**
- `play_mode=flat` (already at the top of gotvr.ini). Start the game and leave it on the main screen with the PC unlocked.
- Installed: xinput1_4.dll (0.18.47 + the W0 logging) and GoTVRHost.exe (logs the runtime's extensions on the next VR start).
- After each block below, read gotvr.log through the device bridge.

## Combat stage 1 (0.18.47)

1. **Template.** Near an enemy camp, land one plain light attack (LMB).
   - Expect `STRIKE: light hit template taken ...` with flags 0x03C00041 and the health change.
   - Also expect the +0x170 payload, the +50 / +168 objects, and list counts +1D0 / +1E8.
   - One heavy attack gives the heavy template.
2. **Registry.** Ctrl+Shift+J lists the enemies. They should be hostile, with health and positions. Check enemy z against
   Jin's z: is +0x150 the feet?
3. **Strike.** Ctrl+Shift+H near a hostile enemy.
   - `STRIKE hotkey (light) -> ... health a -> b` with b = a + the template damage.
   - The enemy reacts the way it does to a game blow (flinch, sound, blood); confirm with a screenshot.
   - No "the game kept the message" in the log.
4. **Kill.** Ctrl+Shift+K: a killing blow with the death reaction. Then a plain H on a low-health enemy should turn into a
   killing blow by itself.
5. **Safety:**
   - Strikes with no enemy near → refused.
   - After a load / fast travel → the registry is emptied by the game's weak handles; no crash.
   - Repeated strikes (20 in a row): stable, and the pool returns every message.
   - A dog (class 16) if one is near.
6. **Not testable flat:** the VR blade contact and how it feels. The decision core is self-tested; the owner tests in the headset.

## Wrist HUD (docs/WRIST_HUD.md)

1. **The HUD rectangle (W1).** A screenshot in combat, with the HUD option set to always show health / resolve if the game
   has one. Measure the bottom-left health + resolve cluster as fractions of the screen and save it as `wrist_hud_rect`.
   Check with the HUD in and out of combat, and at another resolution if possible.
2. **Resolve (W0).**
   - Heal with resolve (the heal key). Expect `VITALS: a resolve heal on Jin ... called from` / `Jin healed ... called from`
     with game rva frames. Decompile those frames to find the field the heal subtracts from.
   - Also tag a kill, a parry and a special art (resolve gain / spend) for the confirmation pass.
3. **The pass boundary for W1b (world space).** Census the passes after TAA / tonemap and before the UI composite in flat
   (the render-pass atlas). This picks the point where the HUD quad is drawn against the game's depth.

## Guard trace: our own block / parry signal (0.18.73, round 2 in 0.18.75, flat play)

Goal: find where the game decides block vs parry vs hit, so the mod can send that decision itself instead of pressing the guard.

Setup: `play_mode=flat` in `GoTVR\gotvr.ini`. `guard_trace=1` and `guard_trace_dr=1` are written by default. Start the game
flat, sword drawn, and go to one or two plain swordsmen (no archers or brutes first). If the game stutters badly, quit, set
`guard_trace_dr=0`, and run again.

1. **Unguarded hits (3-4):** stand still and let blows land without blocking.
2. **Held blocks (4-6):** hold block (Q or LB) well before the blow and keep it held.
3. **Parries (4-6):** tap block just before each blow lands, so the game shows its parry flash. Perfect parries count too.
4. **Experiment (needs 1 + 2 first):** press Ctrl+Shift+B. For 20 s, do NOT block and let 2-3 blows land. The mod writes the
   record fields it learned from your guarded blows. If the game guards those blows by itself, that is our block signal.
5. Optional: a spearman, and a dog bite, guarded and unguarded.
6. **Red and blue glints (as many as you can, 5+ of each):** fight enemies that use them (a brute or spearman for red;
   swordsmen's blue). The moment you SEE a glint, press:
   - F5 or Mouse 4 (back side button) = RED
   - F6 or Mouse 5 (front side button) = BLUE

   Then deal with the attack as usual (dodge the red, parry the blue). Press the key as soon as you see the glint; it only
   needs to be roughly on time.

Round 2 (0.18.75) is the same session. The new lines are `GTR HITREC` (each enemy blow's record at the hit, with its chain),
`GTR STATE` (interaction state changes, e.g. a parry), `GTR EVENTS` and `GLINT EVENTS` (event-bus ids). The read watchpoints
are off. Most useful: several held blocks, several parries, some unguarded hits, and 5+ glints of each colour.

What the log shows (GTR lines):
- `GTR BLOW`: each enemy blow on Jin, with:
  - the record before and after the game's submit,
  - whether it was cancelled (parried) or guarded,
  - how long block had been held,
  - Jin's guard flags,
  - the call chain.
- `GTR SELF`: the parry reward. Its call chain leads to the parry decision.
- `GTR DIFF`: the record fields that tell guarded from unguarded.
- `GTR NEAR` and `GTR READERS`: the game instructions that read Jin's guard fields at the moment of a blow.
- `GLINT TAG`: per tag, what changed on that enemy in the second before your key, and its script events.
- `GLINT LEARN`: the enemy fields that change before (nearly) every red or blue glint but seldom otherwise. This is the early
  warning the VR mod lacks today.

Afterwards: decompile the decision functions from the chains and readers. Then write the block / parry signal into the
record, or call the decision code directly, from the VR blade.

## Guard trace round 3 (0.18.77, flat play): the game's own spark / clang, red and blue attacks

Setup: `play_mode=flat` in `GoTVR\gotvr.ini`. Record the screen with Win+Alt+R in clips of about 3 minutes or less. No F5/F6
needed; the video finds the glints.
1. **Block 2-3 blows** with block held well before them. The mod learns a real guarded blow and its tags.
2. **Ctrl+Shift+N**, then let 2-3 blows land WITHOUT blocking. The mod sends the full guard signal. Does the game spark /
   clang / play Jin's block reaction? (The video shows it.)
3. **Glint attackers:** fight brutes, spearmen and swordsmen that do red and blue attacks. Get as many glints as possible;
   dodge the reds, parry the blues as usual.
4. Send the clips. The log and `GoTVR\gtr_attacks.bin` are picked up from the game folder.

Analysis: tools/glint_video.py finds the glints and aligns the video to the log. Each glint is matched to the enemy's
wind-up dump in gtr_attacks.bin; red vs blue vs plain attacks are then compared field by field.

## Guard trace round 4 (0.18.78, flat play)

Same as round 3: record with Win+Alt+R (clips of 3 minutes or less), `play_mode=flat`.
1. Ctrl+Shift+N (fixed), then 2-3 blows without blocking. Does the game spark / clang / play Jin's block reaction?
2. Long glint fights: as many red AND blue attacks as possible, from several enemy types (swordsmen, spearmen, brutes, shield
   men). Dodge reds, parry blues. Two or three clips.

## Guard trace round 5 (0.18.79, flat play)

Record with Win+Alt+R as before (clips of 3 minutes or less). No hotkeys needed.
1. Hold block well before 3-4 ordinary blows (blocked).
2. Take 2-3 ordinary hits without blocking.
3. HOLD block against 2-3 BLUE attacks (they should break through).
4. PARRY 2-3 blue attacks (tap block just before they land).
5. A few RED attacks (dodge, or let one hit).

## Guard trace round 6 (0.18.80, flat play): our own block and parry

Record with Win+Alt+R (clips of 3 minutes or less), `play_mode=flat`. Don't press block or parry during steps 1-3.
1. **Ctrl+Shift+B**, then let 3-4 ordinary blows land. Do you see the game's block spark and clang, and does the attacker recoil? Does
   Jin lose health?
2. **Ctrl+Shift+N**, then let 3-4 blows land: perfect parry. Does the attacker play its parried animation (slow motion, gold flash)?
3. **Ctrl+Shift+P**, then 3-4 blows: ordinary parry.
4. Without hotkeys: hold block against 2 blows, then parry 2 the normal way (to compare with the game's own).
5. Red and blue attackers: press **F5** at each red glint and **F6** at each blue one. The log compares each tag with the mod's verdict.

## Round 7 (0.18.87, flat play): katana sounds and render captures

About 15 minutes. Nothing needs recording except the optional part C.

### Before you start

The test keys are Insert, Delete and End, pressed on their own (no Ctrl or Shift), so they never crouch Jin or open the
stance menu.


1. In `GoTVR\gotvr.ini`, set `play_mode = flat`.
2. In the game's graphics menu, set anti-aliasing to **TAA**. The captures must show the same anti-aliasing VR uses.
3. Load a save outdoors with some enemies nearby but not yet fighting you. A quiet field is fine for parts A and B.

### Part A: teach the mod the katana sounds

The mod has no sound files of its own. It plays the game's own sounds, but it first has to find which of the game's thousands of
sound IDs is the sword whoosh, the draw and the sheathe. It does that by watching which sound plays every time you swing, draw or
sheathe, and not while you stand still.

1. **Light swings:** with the sword out, do 5 light attacks into the air (left mouse, or X on a pad), about one a second.
2. **Heavy swings:** then 5 heavy attacks (right mouse, or Y on a pad).
3. **Draws:** press **Delete**, then within a second draw the sword with the game's own key. Sheathe it again any way you like.
   Do this 3 times. The key tells the mod "a draw is coming".
4. **Sheathes:** with the sword out, press **End**, then within a second sheathe it with the game's own key. Do this 3 times.
5. **Baseline:** stand still, hands off, for 30 seconds. This tells the mod what the background sounds are, so it doesn't pick
   wind or birds by mistake.

Nothing changes on screen. When it works, the log has lines like `SOUND: the game's light swing sound is event 0x...`, and the ID
is saved to gotvr.ini (`sound_swing_event` and so on). VR then plays those sounds from your own sword.

### Part B: render captures

**What a capture is.** Each frame the game draws two images you never see, alongside the picture:
- **Motion vectors:** for every pixel, how far it moved since the last frame. The game's TAA uses them to line up the previous
  frame with this one before blending the two. The ghost hand in VR is TAA fetching the previous frame from the wrong place,
  which means wrong motion vectors on the arm.
- **Depth:** for every pixel, how far away it is. The headset needs this to warp a repeated frame correctly (the Spacewarp
  depth layer).

**Insert** copies both of those images out of the game half a second after you press it. It saves them as two files in
the `GoTVR` folder (`cap_0_velocity.raw` and `cap_0_depth.raw`, then `cap_1_...` and so on) and writes a summary to the log.
- It is not a screenshot. You see nothing on screen, maybe a tiny hitch.
- It does not need a video.

Two ways to press it:
- **Once:** captures half a second later. Use this when you want a picture of what is on screen now.
- **Twice quickly** (within half a second): waits for your next attack (left mouse or pad X) and captures 0.2 s after it, in
  the middle of the swing. Use this for the swing, because you can't press the hotkey and swing at the same moment.

Wait about 2 seconds between captures. The five captures, each one answers one question:

1. **Standing still.** Sword sheathed, don't touch the mouse or keyboard, press Insert once, keep still for a second.
   This is the reference: almost nothing should be moving.
2. **Mid-swing.** Sword out, camera still. Press Insert twice quickly, then do one light attack without moving the
   mouse. *Question: does the game give Jin's swinging sword and arm their own motion? This decides how the ghost gets fixed.*
3. **Camera pan.** Start turning the camera slowly and steadily with the mouse, press Insert once, keep turning for
   another second. *Question: how the motion numbers are scaled, from a movement we know.*
4. **Running sideways.** Run sideways (A or D) past a wall, a fence or trees, press Insert once while running. *Question:
   do near things move more than far things in the motion image, as they should?*
5. **Near and far.** Stand right in front of a wall, fence or rock (within 2 m) so it fills the middle of the screen, press
   Insert once. Then turn to face open landscape with sky, and press it once more. That makes 6 captures in total.
   *Question: which end of the depth range means near. The headset needs this the right way round.*

In the log, each capture shows as:
- `HOTKEY Insert: render capture in 0.5 s`;
- then `CAPTURE: velocity ... copied` and `CAPTURE: depth ... copied`;
- a moment later, `CAPTURE #n velocity: ... % of the image moves` with a 16 x 9 grid of numbers (how much of each part of the
  screen moved) and `CAPTURE #n depth: values ... .. ...`.
- If a line says `not read` instead, keep going and tell me which step.

The files are large (tens of MB each). You don't need to send them: tell me when you're done and I'll read the log and the files
from your game folder myself.

### Part C (optional, record this one with Win+Alt+R): glint check

Fight a group that has red and blue attackers. Press **F5** (or Mouse 4) when you see a red glint and **F6** (or Mouse 5) when you
see a blue one. The log checks each press against the mod's own verdict on that attack. They should agree.

### Round 7 results (0.18.87)

- Captures: all 6 taken. Motion vectors and depth decoded (docs/RENDER_PLAN.md, "Flat round 7 results").
- Sounds:
  - Heavy swing learned: 0x57a4ac64, tied with four other ids at 83 %.
  - Sheathe learned: 0xff2b4871, tied with four at 100 %.
  - Light swing not learned. The best id is at 28 %: each combo step plays a different whoosh.
  - Draw not learned. 20 stray Delete edges arrived at the start screen. From 0.18.88 tags count only with Jin loaded, and once
    per 2 s.

## Round 8 (0.18.91, flat play): relearn the katana sounds (weapon sounds only)

About 5 minutes, no video. `play_mode = flat`. The learner now only listens to Jin's own sword / hand sound objects.
1. Load into the world and wait 5 s (the log says `katana sounds: Jin's model ...`).
2. Draw the sword. 10 light attacks into the air, about one a second; then 6 heavy attacks.
3. **Delete**, then draw with the game's key. Sheathe any way. Do this 3 times.
4. With the sword out, **End**, then sheathe with the game's key. Do this 3 times.
5. Stand still for 30 s.
6. Check by ear: **PageDown** plays each learned sound at Jin, one after another (light swings, heavy swings, draw, sheathe
   candidates; the log names each). **PageUp** drops the one just played if it isn't a sword sound. For a draw / sheathe candidate,
   **Home** makes it THE draw / sheathe sound.

## Round 9 (0.18.93, flat play): everything to test in flat, one session

About 20 minutes, no video needed. In `GoTVR\gotvr.ini` set `play_mode = flat` (and `hotkeys = 1`). Set it back to `vr` afterwards.
Keys used here: Delete, End, PageDown, PageUp, Home, F9, F10, F11. **No Shift or C anywhere.** In flat play the other F-keys do
nothing, and F8 is MARK.

### A. Katana sounds, weapon sounds only (round 8, not done yet; about 5 minutes)

1. Load into the world and wait 5 s (the log says `katana sounds: Jin's model ...`).
2. Draw the sword. 10 light attacks into the air, about one a second; then 6 heavy attacks.
3. **Delete**, then draw with the game's key. Sheathe any way. Do this 3 times.
4. With the sword out, **End**, then sheathe with the game's key. Do this 3 times.
5. Stand still for 30 s.
6. Check by ear:
   - **PageDown** plays each learned sound at Jin, one after another (light swings, heavy swings, then the draw and sheathe
     candidates). The log names each one.
   - **PageUp** drops the one just played if it isn't a sword sound.
   - For a draw / sheathe candidate, **Home** makes it THE draw / sheathe sound.

### B. Draw scan: what the game changes when it draws (about 5 minutes)

This finds the game's own "sword drawn" state, so the mod can later set it without the draw animation and the forced stance.
Nothing to press until step 3; the mod watches Jin's sword joint by itself.

1. Out of combat, on open ground. Draw the sword with the game's key and **hold it for 6 s** without attacking. Sheathe it with the
   game's key and **wait 6 s**.
2. Repeat 5 times: twice standing still, twice walking slowly, once next to your horse. Each time, wait the full 6 s after the draw
   and after the sheathe. The log says `DSCAN: the game's sword is DRAWN / SHEATHED` and `DSCAN: ... snapshot`.
3. After the third draw / sheathe pair, the log says `DWATCH: group 1 of N armed`. Draw once more and sheathe once more (6 s each).
   That logs `DWATCH write` lines: the game code that changed the state.
4. Press **F9** (the next 4 candidates), then draw and sheathe again (6 s each). Do this for up to 3 more groups, or until F9 says
   there are no more.

If the game stutters for a moment right after each draw or sheathe, that is the scan (about 2 ms, flat play only).

### C. Enemy guard (about 3 minutes)

Near a group of ordinary swordsmen (not a duel, no dogs), standing within 6 m of one:
1. **F10** = a light katana blow on the nearest hostile enemy. Press it about twice a second, 8 times. Expect `ENEMY GUARD:` lines in
   the log: after 1-3 blows the enemy guards one (no damage, a clang).
2. **F11** = a heavy blow. Do F10 until a guard, then F11 at once. Expect `your heavy blow broke its guard` and damage.
3. Wait 3 s between F10 presses for a while: the count starts again after 2 s, so it should guard less.
4. **Experimental, optional:** quit, set `enemy_block_game = 1`, start again and repeat step 1. The guarded blow then also goes to the
   game, marked guarded. Tell me what the enemy does on a guarded blow (a block animation, a spark, nothing, or a problem). Set it
   back to 0 afterwards.

### Round 9 results (0.18.93) and what to redo in 0.18.94

- A (sounds): learned. Draw 0x50b523ca; sheathe 0x3b5d0961; light set 0x57a4ac64, 0x3fc489ed, 0xa0335ff6, 0x54729ff4 (owner dropped
  0xa390d235).
  - PageDown logged every audition, but nothing was heard. Fixed in 0.18.94.
  - The heavy sounds learned here replaced session 36's, which the owner says were right. Session 36's are restored in 0.18.94.
- B (draw scan): 22 candidates after 3 draws / 2 sheathes.
  - DWATCH armed twice and switched itself off at once (a timer bug), so no writes were caught.
  - The second F9 froze the game: a trap while the watchpoints were being cleared.
  - The state flapped between drawn and sheathed: flat's drawn stance is 84-85 cm, parked 95-96 cm.
  - All fixed in 0.18.94.
- C (enemy guard): not tested yet.

**Redo in 0.18.94:**
- A, step 6 only: PageDown should now be audible. It needs Jin's sword sound object, so draw once first.
- B in full: stand still with the sword sheathed for a moment first, until the log says `DSCAN: the game's sword is parked at ...`.
- C.

### After round 9

Send the log (I can read it from the game folder). Tell me anything odd: a crash, a long freeze, a sound that isn't a sword sound.

## Round 10 (0.18.95, flat play): draw tag, block while sheathed, enemy guard, sounds

About 15 minutes. `play_mode = flat`. Keys: F2, F3, F4, F7, F9, F10, F11, PageDown / PageUp / Home. No Shift anywhere.

### A. Draw tag (the main test)

1. With the sword **sheathed**, out of combat, stand still a moment (the log says `DSCAN: the game's sword is parked`).
2. Press **F2** (log: `DRAW TAG: tag 0xcb ADDED`). Watch Jin for 10 s:
   - Does he change stance or idle?
   - Does he hold a direction when you walk sideways or backward (like the drawn stance)?
   - Does the sword appear in his hand?
3. Walk around for 10 s. Press **F2** again (removed). Tell me what changed, if anything.

### B. Block while sheathed

1. Near one ordinary swordsman, sword **sheathed**. Press **F2** (tag on), then **F7** (block signal, 20 s). Let him attack 3 times
   without pressing anything.
2. Press **F2** again (tag off), then **F7** again, and let him attack 3 more times.
3. Tell me: did Jin block (spark, clang, no damage) in step 1, in step 2, or neither? The log says it too (`GTR CONTACT ... BLOCKED ...
   Jin's sword SHEATHED`).

### C. Who adds the drawn tag

1. Sheathed, stand still. Press **F9**: the log says `DWATCH: group 1 ... (fixed)`.
2. Draw with the game's key, hold 6 s, sheathe, hold 6 s.

### D. Enemy guard with its own guard

1. **F10** on a swordsman, a few times, while he holds his guard up (before he attacks) and while he doesn't.
   The log says `its own guard flag SET / clear` each time.
2. If `enemy_block_game = 1` is set, tell me what the enemy does on a guarded blow.

### E. Sounds (round 9 A, step 6)

Draw the sword once, then **PageDown** through the sounds (PageUp drops one, Home picks the draw / sheathe sound).

### Round 10 results (0.18.95)

- A: F2 changed nothing; the tag alone doesn't make Jin drawn.
- B: blocks were taken with the sword sheathed (109 contacts); the block reaction drew the sword itself. Blue attacks weren't blocked.
- C: done (the fixed-field watch).
- D: the enemy guard flag reads right. enemy_block_game = 1 (0.18.95: guard marks) gave sound and blood, but no guard bar and no
  damage; reworked in 0.18.96.
- E: not done.

## Round 11 (0.18.96, flat, short)

1. With `enemy_block_game = 1`: F10 on a swordsman, both while he holds his guard and while he doesn't. Tell me what you see (guard
   bar, his block reaction, damage).
2. The sounds: draw once, then PageDown through them.

## Round 12 (0.19.0, flat play): drawing the sword OURSELVES (about 10 minutes)

Goal: find the switch that puts the drawn sword in Jin's hand, so the mod can flip it itself in VR with no draw animation and no stance.

`play_mode = flat`. Keys: F2 and Ctrl+F9 only (no Shift). Sword **sheathed**, out of combat, standing still, third-person camera
looking at Jin's left hip.

### A. Force the "drawn" switch (F2 steps through 4 modes)

1. Press **F2** (mode 1). Look for 10 s:
   - Is there a sword floating about 45 cm above the katana on his hip? The mod lifts the drawn sword's joint there so you can see
     whether its model is shown.
   - Is the sheath now empty?
   - Did Jin's stance or idle change?
   - Walk around: does he walk like the drawn stance (strafing, facing one way, slower)?
2. **F2** again (mode 2), same checks.
3. **F2** again (mode 3, adds the drawn tag too), same checks.
4. **F2** again = off. Everything should go back to normal.

Tell me for each mode: sword visible above the hip (yes/no), sheath empty (yes/no), stance / walk changed (yes/no).

### B. Who reads the switch (Ctrl+F9)

1. Sheathed, standing still. Press **Ctrl+F9** (log: `DWATCH READ ... for 15 s`).
2. Within 15 s: draw with the game's key, wait 3 s, sheathe with the game's key.
3. Wait until the log says `DWATCH READ summary`. Every piece of game code that reads the switch is logged once, so I can trace in
   Ghidra which reader shows the sword model and which one sets the stance.

### Round 12 results (0.19.0)

- F2 (forcing the "combat action active" bytes, 3 variants): no sword appeared, nothing changed. The drawn katana's model is not switched
  by those bytes.
- Ctrl+F9: the readers of those bytes on the game thread read a neighbouring byte (+0x2FD); the +0x2FE reader is outside the game's
  code. A dead end for the model.

## Round 13 (0.19.1, flat play): find where the drawn katana's MODEL is attached (about 8 minutes)

The draw scan now also looks inside Jin's model (the object that carries his skeleton and the models attached to it), where the drawn
katana's model should be switched on.

`play_mode = flat`. Sword sheathed, out of combat, standing still.
1. Draw with the game's key, hold **6 s**, sheathe, hold **6 s**. Do this **4 times** (stand still each time).
   - The log says `DSCAN: Jin's model node ... scanned too`, and after the 3rd pair `DWATCH: group 1 ... armed`.
2. After `DWATCH ... armed`: draw, hold 6 s, sheathe, hold 6 s.
3. Press **F9**, then draw, hold 6 s, sheathe, hold 6 s. Do this 3 times (groups 2-4).

That's all; send the log. The watch logs the game code that switches the katana's model between the sheath and the hand.

### Round 13 results (0.19.1)

- The model node was not scanned: the hero's own objects filled all 640 scan slots first. Fixed in 0.19.2 (node first).
- More important: in flat, the mod's pose edits changed Jin's model-space pose but not the world matrices the game draws from. Round
  12's F2 test lifted the drawn sword's joint where nothing could show it, so it proved nothing. 0.19.2 writes the world matrix too.

## Round 14 (0.19.2, flat play): find the blade, and redo F2 (about 10 minutes)

`play_mode = flat`. Sword **sheathed**, out of combat, standing still, the camera looking at Jin's left hip from the side. No Shift.

### A. Which joint carries the blade alone (the main test)

1. Press **Ctrl+F2**. One joint near the katana is lifted 25 cm (only that joint, not the ones attached to it).
2. Look at the hip and **count your presses**. Note what rose: the whole katana, the blade only, the sheath only, a cord / tassel, or
   nothing.
3. Press **Ctrl+F2** again for the next joint. Go through them all (the log lists how many; about 10-30). It wraps around at the end.
4. **Ctrl+F1** = probe off.

Tell me the press numbers where **the blade (with its hilt) rose without the sheath**, and where the sheath rose without the blade.

### B. F2 again (now actually visible)

**F2** steps through modes 1-3 and off, as in round 12. Look for a sword appearing about 45 cm above the katana.

### C. Draw scan of Jin's model

Draw with the game's key, hold 6 s, sheathe, hold 6 s, 4 times. Then, after `DWATCH ... armed`: draw / sheathe once more. Then F9 and
draw / sheathe, 3 times.

## Round 15 (0.19.5, flat play): which game event puts the drawn sword in Jin's hand (about 8 minutes)

Rounds 12-14 showed the drawn katana model only exists while the game's combat stance runs (joint 591 = katana + sheath as one mesh, 592 = empty attach point, 593 = tanto). 0.19.5 records every event on the game's event bus around the moment the drawn sword appears, and lets one be sent again alone.

1. Load a save, stand still sheathed for 2 seconds (the mod learns where the drawn-sword joint parks).
2. Draw the sword the normal flat way, wait 2 s, sheathe. Do this twice. The log gets `DRAW EVENTS #n` blocks and a `DRAW EVENTS: N candidates for Ctrl+F4` line.
3. Sheathed, press **Ctrl+F4** once, hold ~0.5 s, wait 2 seconds and watch Jin's hand. Repeat through all candidates. Note any press where a katana shows in his hand, the stance starts, or anything else changes. The log line `DRAW EVENT result` says whether the game's sword left its park spot.
4. Quit and send the log.

Ctrl+F2 / Ctrl+F3 / F2 are not needed this round.

## Round 16 (0.19.6, flat play): the drawn-sword mode's states without the mode (about 5 minutes)

1. Load, stand sheathed 2 s, draw and sheathe once (needed: the mod learns the controller's thread).
2. Sheathed, Ctrl+F4 (hold ~0.5 s), wait 3 s, look at Jin's hand and walk around a little (is he slowed? facing locked?). Four steps: A alone, B alone, A+B, off.
3. Quit and send the log.

## After the session

Report what passed, fix what didn't, and update BUGLOG / COMBAT_FINDINGS / WRIST_HUD. No git push unless the owner says.
