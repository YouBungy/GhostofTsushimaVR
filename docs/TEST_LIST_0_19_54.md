# Test list before bows (GoTVR 0.19.54 / host 0.16.1)

Unknown attacks already have no wind-up guard: only an attack learned as melee (it hit, was blocked or was parried once) is protected.

## Flat (play_mode=flat, a real controller)
- [ ] **Crouch at a jog:** stick fully forward, no sprint, press R3. Does Jin crouch at once, or only when he stops?

## VR: combat
- [ ] **Stumble-past:** hold the blade still and let enemies stumble past you, both sides. Expect no damage (log: "the enemy moved into the
      blade" / "STUMBLING").
- [ ] **Perfect parry:** no hit without the blade touching. A swing begun after the parry steps in and lands x2.5.
- [ ] **Turn after a parry:** a plain parry still turns you toward a fleeing enemy; a perfect parry never turns you.
- [ ] **One hit per entry:** hit an enemy, keep the blade inside it and wiggle (no 2nd hit). Pull fully out, swing again (it hits).
- [ ] **One enemy per swing:** sweep through two enemies side by side; only the first is hit.
- [ ] **Wind-up guard:** let a new attack type hit / block / parry once (log "WIND-UP: ... learned"). Then swing into that enemy's next
      wind-up / strike (no damage, "DEFLECT").
- [ ] **Saved attack types:** in the next session the log says "melee attack types loaded" and "saved melee attack - protected".
- [ ] **Crawling enemies:** can be killed.
- [ ] **Swinging into their sword:** a clash, no damage (log: "Jin's arm joints shifted by ...", WEAPON/total "found" above 0).
- [ ] **Near the guard:** an enemy touching the first 15 cm above the guard is not cut.
- [ ] **Not broken:** parrying, blocking, guard break, ordinary cuts and kills.

## VR: rendering
- [ ] **DLSS shadows:** do they still slide with your view? If yes, try `dlss_per_eye=0`, then `dlss_shadows_per_eye=0`, and say which
      looks best.
- [ ] **DLSS still:** standing still, does the picture still shimmer?
- [ ] **Foveated rendering:** FPS and how the edges look at `foveated_rendering` 0, 2 and 3. Menus and the HUD stay sharp.
- [ ] **World UI:** prompts sit on their objects and health bars above enemies' heads, steady, with no black boxes and no copy on the HUD.

## VR: movement
- [ ] **Crouch:** standing, jogging and sprinting a few times each (log `CROUCH:` tally).

Send gotvr.log + host.log after each session.
