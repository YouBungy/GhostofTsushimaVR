# Headset test list (GoTVR 0.22.95 - 0.22.96)

Everything since the last headset session that still needs your eyes, plus the hotkeys. Install `xinput1_4.dll` (0.22.96). Your
`gotvr.ini` stays as it is. Send `gotvr.log` and `host.log` after the session. Items marked **new** have not been tried in the headset yet.

## 1. Throwables at the hip (0.22.92) - new
- [ ] **Take from the hip:** grip at your right hip with a free hand. You get the hip's selection: the kunai, the sticky bomb or the smoke
      bomb, whichever the game's quick-fire has selected (unlocked, in stock).
- [ ] **Cycle while holding one from the hip:** **Y** = next, **X** = previous (kunai -> sticky -> smoke -> kunai). The thing in your hand
      changes with it, with a short tick. One step per press.
- [ ] **None in stock:** a kind you have none of is skipped; with nothing at all, nothing to take.
- [ ] **Throw each:** the kunai (direct, as before); the sticky bomb sticks to the enemy you meant; the smoke bomb lands where you threw it.
- [ ] **Put back:** open the hand without swinging - nothing is used.

## 2. The bombs' real models in your hand (0.22.94 / 0.22.95) - new
- [ ] **Sticky bomb:** the pouch with its plug sits in your palm - no wait: the model shows the moment you take it (0.22.95 loads both
      models hidden about 3 s after a load, in the background).
- [ ] **Smoke bomb:** the round ball at your fingers, same.
- [ ] **Both hands:** take each with the left hand too (mirrored).
- [ ] **After a throw / put back:** the model is gone from your hand, and the thrown bomb flies as before.
- [ ] **After a fast travel / reload:** take a bomb again a few seconds after the load - the model is there.
- [ ] **Frame rate:** no drop when a level loads, when you take a bomb, or while you hold one (the log's `census/s` and `AFWTIME` lines).

## 3. Grip keys on what you hold (0.22.89; bombs added in 0.22.95) - new for the bombs
Hold the item in your hand, then on the keyboard:
- [ ] **Ctrl+Alt+Up / Down:** forward / back 1 cm. **Ctrl+Alt+Right / Left:** right / left 1 cm.
- [ ] **Ctrl+Alt+9 / 0:** up / down 1 cm (kept within 30 cm).
- [ ] **Ctrl+Alt+I / K:** pitch, **J / L:** yaw, **U / O:** roll (5 deg each).
- [ ] **Ctrl+Alt+P:** back to the default.
- [ ] Works on: the kunai (`throw_kunai_model_grip`), the sticky bomb (`throw_gadget_grip_sticky`), the smoke bomb (`throw_gadget_grip_smoke`),
      the black powder bomb / wind chime / firecracker (`throw_gadget_grip_powder` / `_chime` / `_fire`). Each press is saved in gotvr.ini
      `[controls]` and logged (`HOTKEY Ctrl+Alt+...`), with a short rumble in that hand.
- [ ] With nothing thrown in your hand, the same keys do what they did before (the bow's turn, the blowgun's grip).

## 4. The pouch behind your back (0.22.80-0.22.92)
- [ ] **Take:** grip behind your lower back - the aimed three only (black powder bomb, wind chime, firecracker). **X / Y** cycle them.
- [ ] **Arc:** raise the free hand above your shoulder and hold it still - amber dots, a green marker (red on an enemy).
- [ ] **Throw along the arc** (within 60 deg of it) and lands on the marker; outside it, your own throw decides.
- [ ] **Model in hand:** the game's own THROW model (the black powder bomb with its lit fuse).

## 5. 0.22.96 checks (review 0.22.95) - new
Play with research off (`debug_throw_research=0`, `debug_hotkeys=0` - your INI's defaults).
- [ ] **Two gadgets at once:** hold a bomb from the pouch in one hand, then try to take a second gadget with the other hand - from the
      pouch, and from the hip with the sticky or smoke bomb selected. Nothing is taken (no take rumble). A kunai from the hip still is,
      and X / Y on that kunai does not turn it into a bomb. Put the first one back: now the other hand can take one.
- [ ] **Lost tracking while holding a bomb:** hold a sticky or smoke bomb and cover that controller (or move it behind your back out of the
      headset's view) for a second or two. The model must vanish, not hang in the air where the hand was; the log's `BOMB MODEL/10s` line counts
      "ticks hidden for a lost hand". When tracking comes back, the throwable has been put away (as before) - take it again.
- [ ] **Five fast travels with a bomb model made:** take a sticky bomb once (the model shows), put it back, then fast travel five times in a
      row; after each arrival wait a few seconds, take a sticky bomb and a smoke bomb. Each time: the model shows at once, nothing floats where
      you stood before, no crash, no stutter on arrival. The log: one `BOMB MODEL: ... made` pair per load, no "did not take a weak handle".
- [ ] **Frame rate as before:** compare a minute standing still and a minute fighting with 0.22.95's numbers (log `census/s`).
- [ ] **Optional, the faster memory checks:** set `perf_fast_memcheck=2` in gotvr.ini and play ten minutes as above (fights, fast travel, a
      menu, a cutscene). The log says "the safe copy's self-test passed". If anything crashes or looks wrong, set it back to 1 and send the log.

## 6. Not broken (quick checks)
- [ ] Katana: draw, swing, block, parry, sheathe; stance specials (left trigger); Ghost Stance (both sticks).
- [ ] Bow and blowgun (X with the bow up switches); arrows over the shoulder.
- [ ] Kunai from the hip with the katana in the other hand.
- [ ] Riding: the reins in your fists.
- [ ] AFW on (the default) looks as before; fps as before.

## Hotkeys (keyboard, VR)
**Hands and view**
- **F1 / F2 / F3:** both hands' pitch / yaw / roll +5 deg (**Shift** = -5). **Ctrl+F1 / F2 / F3:** the wrist point back / up / toward the
  thumb 1 cm (**Shift** = the other way). Saved.
- **Ctrl+Alt+F1:** the HUD on / off. **Ctrl+Alt+F2:** the headset render size (square / the game's own). **Ctrl+Alt+F3:** the letterbox crop.
- **F4:** the HUD panel stays in the room / fixed to your view. **F9:** the HUD panel's width (then off).
- **F5:** first person on / off. **F6:** the history preset (next). **F7:** the culling camera follows your head.
- **F8:** fast head turns mode. **F10:** the theatre screen always / auto. **F11:** recentre.
- **Ctrl+Alt+F12:** same-frame stereo (the second render) - cycles its states. **Ctrl+Alt+W:** AFW on / off (needs `vr_afw=1` at start).
- **Ctrl+Alt+Y:** the foveated solo diagnostic (leave off).

**The katana**
- **Ctrl+PageDown / PageUp:** the right hand 1 cm down / up the hilt. **Ctrl+End / Home:** the left hand 1 cm down / up the sheath.

**What you hold (Ctrl+Alt, saved)**
- A throwable in your hand (kunai, any bomb, chime, firecracker): **Up / Down / Right / Left, 9 / 0, I / K, J / L, U / O, P** - section 3.
- The bow (nothing thrown in hand): **I / K, J / L, U / O** turn the bow's grip 5 deg, **P** resets.
- The arrow in your hand: **T / G** up / down 0.5 cm, **F / H** back / forward 1 cm.
- The blowgun: **1** turns the tube 90 deg, **2** flips it, **3 / 4** slide along, **5 / 6** across, **7 / 8** turn the hand about the tube
  15 deg, **9 / 0** up / down, **Up / Down / Right / Left** the whole blowgun and hand 1 cm.
- The reins (riding): **Z / X** forward / back 1 cm, **N / M** down / up 1 cm.

**Controller (throwables)**
- **X / Y while holding from the hip:** previous / next of kunai, sticky bomb, smoke bomb.
- **X / Y while holding from the pouch:** previous / next of black powder bomb, wind chime, firecracker.

Research keys (captures, A/B switches, probes) answer only with `debug_hotkeys=1`.
