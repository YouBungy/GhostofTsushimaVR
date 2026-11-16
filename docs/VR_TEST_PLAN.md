# VR test plan: everything since the last headset session (0.18.82 → 0.18.89)

The last VR session (GoTTest1.mp4) ran 0.18.82, before the mod used the game's own block and parry. This list covers what changed
since then, most important first. Install `xinput1_4.dll` and `GoTVR\GoTVRHost.exe` (both changed). The gotvr.ini defaults are
right unless a step says otherwise. Record with the headset if you can, and send the log afterwards (I can read it from your game
folder).

## 0.18.99 (session 39 fixes) - test these first

1. Swing the katana around for a while: the whoosh should keep playing (at most about two per second) and not stop after two.
2. Parry an enemy's strike: the enemy should take no damage from the parry itself. Then cut it: that cut should land.

## 0.18.98 (session 38 fixes)

1. Draw and sheathe a few times. There should be no stance lock, no slowdown, and the sheath stays on your hip.
2. Sheathe by bringing the tip down into the mouth. Moving the sword up past the mouth should not catch it.
3. Fight a few swordsmen. Your cuts should do damage. After 1-3 cuts in a row the enemy guards one, and after you block or parry, your
   next cut lands.
4. Listen: the light whooshes should be half as loud and not stack up.

## 0.18.97: the hand ghost (UI texture lead) - SKIP (the clear blacked out the screen; it is off)

Swing fast with your head still, over a glossy floor if you can. Then press **Ctrl+Alt+F4** (the clear goes off) and swing again, and
press it once more to turn it back on. Also try **Ctrl+Alt+F1** (HUD in the 3D picture) and back. Tell me in which state the ghost is
there.

## 0.18.96: no game draw (try this first)

Set `sword_no_game_draw = 1` in gotvr.ini. Then:
1. Draw and sheathe a few times, standing and walking. There should be no draw animation and no body turn. The blade leaves the sheath
   and the sheath stays on your hip. Tell me if the sheath comes with it, or if the sword looks wrong (missing hilt, wrong place).
2. Fight: block and parry several attacks. Jin's body should not lock into a direction. The log says
   `the game drew its sword by itself ... put away again`.
3. If anything is worse than before, set it back to 0.

## 0.18.95: riposte (test with the 0.18.93 items)

Perfect-parry an enemy, then swing at it straight away while facing it. You should step in to striking distance; if you are already
close, there is no step. Tell me if the step is too short or too long (`parry_riposte_strike_cm`, 110).

## 0.18.93 additions (test these first)

1. **Two hands:** hold the katana with both hands and make big swings across your body, from right to left past your left hip. The
   left hand should stay on the hilt until you let go of its grip.
2. **Enemy guard:** against a group of swordsmen, slash one enemy quickly several times. After 1-3 blows it should guard one (a clang
   and a rumble, no damage). Then:
   - A charged heavy blow right after a guard should break it and do damage.
   - After you block or parry an enemy's attack, your next blows on it should land.
   - Tell me if it guards too often or too rarely. The settings are `enemy_block_min` / `enemy_block_max` (1 / 3) and
     `enemy_block_window_ms` (2000).

## 1. Block and parry with the katana (0.18.83, the main new feature)

No buttons. Fight a few ordinary swordsmen first.
1. **Block:** hold the katana up in front of you, blade across, as an enemy attacks. Expect the game's own block: a spark, a clang,
   the attacker recoiling, and no damage.
2. **Parry:** stand ready, then move the blade into the enemy's weapon just before the blow lands. Expect the game's parry: the
   attacker staggers.
3. **Perfect parry:** the same, but as late as you can (the last ~0.15 s). Expect the game's perfect-parry effect and its reward.
4. **Blue attacks** (blue glint): holding the blade up should not stop them, but a parry should.
5. **Red attacks** (red glint): neither block nor parry stops them; dodge.
6. **Your own blows** still cut enemies, with no attack animations.

Tell me: which of 1-5 felt right, which didn't trigger, and any blow that was blocked when it shouldn't have been (or the reverse).

## 2. Sheathing (0.18.83)

Sheathe slowly, then quickly, with the blade coming in at an angle. The blade should pivot into the sheath smoothly, with no
sudden rotation when the tip reaches the mouth.

## 3. Katana sounds (0.18.83, 0.18.89)

- **Swings:** each swing plays one of the game's combo whooshes, chosen at random. Slow swings are quiet and fast ones are full
  volume. Listen for anything that isn't a whoosh (a grunt, a cloth rustle). If you hear one, tell me; flat PageDown / PageUp can
  find and drop it later.
- **Heavy swing:** charge and release. You should hear a heavier sound.
- **Sheathe:** the sound plays only while the blade moves, and pauses if you stop halfway.
- **Draw:** may be silent at first. The mod tries to learn it from the game while you draw in VR; it is saved to gotvr.ini as
  `sound_draw_event` once learned.

## 4. Swing step (0.18.84)

Swing at an enemy a few metres away while facing it. Jin steps toward it. The step should start and stop smoothly, not as a sudden
push.

## 5. The hand / sword ghost (0.18.88)

1. Draw the katana, keep your head still, and swing fast. Watch for the faint second hand or blade.
2. Press **F6** until the headset shows **8** squares and swing again; then **9**. Then back to **7** (keep pressing F6; it wraps
   around after 9).
3. In each mode, press **Insert twice**, then swing: that captures both eyes just after the swing.

Tell me which mode looks best and whether 8 or 9 removes the ghost. Also say if 8 or 9 costs frame rate (the log shows it too).

## 6. Pagoda / high places (0.18.82)

Climb something tall (a pagoda roof or a cliff). You should stay in first person.

## 7. The depth layer (0.18.89, optional, last)

This sends each eye's depth to the headset, so a repeated frame can be warped correctly for near and far objects.
1. Play a minute with `xr_depth_layer = 0` (the default) and Virtual Desktop's SSW on. Turn your head quickly past something close
   (a post, a tree trunk) with hills behind it, and remember how it looks.
2. Quit, set `xr_depth_layer = 1` in gotvr.ini, start again and repeat.
3. Tell me if close objects smear or wobble less, or if anything new looks wrong (black edges, flicker, a crash).

The log's `DEPTH/s` line shows whether the depth reached the headset ("host frames with depth"). If the game or the headset
misbehaves, set it back to 0.

## 8. DLSS (optional, only if you want to try it)

Set `vr_aa = dlss` and `dlss_quality = balanced` (or `performance` / `quality`), then restart the game. Look for streaks or
smearing compared with TAA. Set `vr_aa = taa` to go back.

## 0.19.14 drawn chest square (VR, 3 minutes)

1. Draw the katana (grab the hilt), then walk / run / strafe and turn your head and body: Jin's chest should face where you face, not stay locked.
2. Stand still drawn: nothing should look different from before.
3. Report anything odd (twisted waist, shoulders jumping). fp_drawn_chest_square = 0 turns it off.

## 0.19.15 mythic moves + the untested combat fixes (VR checklist)

Before you start: at least 3 resolve, Heavenly Strike and Dance of Wrath unlocked, a camp or patrol you can standoff.

**Standoff**
- [ ] Walk up to a group until the game's standoff prompt shows. Pull the LEFT trigger: the standoff starts. (Away from a prompt the left trigger is still Focus after 0.2 s.)
- [ ] If your katana was out, it is back in the sheath when the standoff starts.
- [ ] When the duel begins, grab the hilt with your right hand (a tick in the right hand = holding).
- [ ] Stay still through the enemy's feints. When he really attacks, pull the blade out: Jin dashes and kills him. Too early = the game's failed standoff.
- [ ] Your arms stay on your controllers the whole time; your katana does not cut anyone during the standoff.
- [ ] Standoff streak (if unlocked): sheathe, grab again, unsheathe on the next attacker.

**Heavenly Strike**
- [ ] In a fight, katana sheathed: hold the RIGHT trigger and unsheathe while facing an enemy (within ~9 m, ~35 deg of where you look). Jin dashes to him and the blow kills; 1 resolve is spent.
- [ ] Without enough resolve: a short double tick on both hands and an ordinary draw.

**Dance of Wrath**
- [ ] Katana sheathed: hold BOTH triggers and unsheathe facing an enemy. Jin dashes to the first one and kills him; 3 resolve are spent.
- [ ] The view then turns to the next enemy (a tick in the left hand). Swing: Jin dashes to him and kills him. Then the third.
- [ ] No swing for 4 s ends it.

**Still untested from 0.18.98 / 0.18.99**
- [ ] Swing whooshes keep playing in a long fight (not only two); light swings are half volume with a short cooldown.
- [ ] Parry an attack: the enemy takes no damage from the parry itself; your next real cut does.
- [ ] Stunlock guard: a long flurry gets guarded, the first cut after your block / deflect / parry always lands.
- [ ] Sheathing only counts moving DOWN into the mouth; moving up past the mouth does not sheathe; the mouth reaches further down.
- [ ] 0.19.14: with the sword drawn, Jin's chest faces where you face while you move.

Settings (gotvr.ini): standoff_vr, heavenly_strike, heavenly_strike_resolve / _kill / _range_cm / _deg, dance_of_wrath, dance_of_wrath_resolve / _kill / _targets / _range_cm / _swing_ms, mythic_strike_cm, mythic_damage_mult; [controls] standoff_left_trigger.

## 0.19.16 changes to check (VR)

- [ ] Standoff: left trigger at the prompt - you stay in FIRST PERSON through the whole standoff. Grab the hilt when the duel starts, unsheathe when he really attacks: the game's dash and kill.
- [ ] Heavenly Strike: sheathed, grab the hilt, hold the right trigger, unsheathe: the GAME's Heavenly Strike plays (its animation on Jin's body; your hands stay on the controllers). Needs the game's resolve.
- [ ] Dance of Wrath: sheathed, both triggers, unsheathe: the GAME's Dance of Wrath plays through its enemies.
- [ ] Parrying: blocking / parrying an attack does not cut that enemy, even if your blade touches him while you meet his strike.
- [ ] Perfect parry: your cuts in the next 2 s land hard (bigger damage, a big thump in both hands), never guarded.
- [ ] Facing one enemy, another attacks you from the side (more than ~70 deg off your view): your blade does not deflect it (you take the hit) - only the enemy you look at is defended.
- [ ] Running: reaching for the hilt is easier (bigger grab radius); walking / standing it is as before.

Settings: parry_view_deg, parry_hold_max_ms, parry_perfect_open_ms, parry_perfect_damage_mult, heavenly_strike_anim_ms, dance_of_wrath_anim_ms, mythic_game_arms, sword_hilt_grab_run_mult.

## 0.19.17 checks (VR)
- [ ] Standoff: left trigger at the prompt; the view stays level, facing where you faced (no looking down from above Jin), first person throughout.
- [ ] Grab the hilt right away (you feel a tick) and keep holding; pulling the blade before the duel puts it back with a buzz. When the enemy attacks in the duel, pull: Jin's dash and kill. After the standoff, still first person.
- [ ] Cuts reach further past the tip (about 35 cm; 65 cm on an enemy you just perfect-parried).
- [ ] Get knocked down to Iron Will (needs the technique and 1 resolve): press B or the heal button - Jin gets back up.

## Full VR checklist for 0.19.24 (2026-10-23 evening)
Setup: 3+ resolve, Heavenly Strike / Dance of Wrath / Iron Will unlocked, a camp you can standoff. Walk and run a few seconds sheathed after loading.
- Parrying: block / parry / perfect parry as in 0.19.17; no damage to the parried enemy from the parry swing or his stumble; a NEW swing after it cuts (perfect parry: hard hit + thump within 2 s).
- Blade resting on an idle enemy, then a swing: cuts. Firecracker thrower: cuttable while throwing. Crawling enemies: cuttable. Reach a bit past the tip.
- Only the enemy you look at is defended (one attacking from the side hits you).
- Drawing: no whoosh from the draw itself; drawing while running puts the sword in your hand at once; note when the sword vanishes in a fight if it does.
- Body: drawn + moving -> the upper body moves like the sheathed walk / run (not jittery); chest faces your view; idle on a log faces the headset; after a long fight Jin is still under you.
- Heavenly Strike (sheathed, right trigger, unsheathe) / Dance of Wrath (both triggers): the game's moves, toward the enemy you face or where you look; animation facing the headset.
- Standoff: left trigger at the prompt; first person, level view; grab the hilt (tick), pulling early puts it back; pull on his real attack = kill; streak: a swing for each next attacker, the view turns to him; the sword stays in your hand; first person afterwards.
- Wrist HUD shows while two-handing; Iron Will: B / heal when knocked down.
- UI research: Ctrl+Shift+U with the grapple prompt on screen, and once with an enemy health bar.
- Older: swing sounds over a long fight; sheathing only counts moving down into the mouth.
