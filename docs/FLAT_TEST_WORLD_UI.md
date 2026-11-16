# Flat test: world-space UI - the health-bar run (v5)

**The prompt run (f58) worked.** Every on-screen prompt sits exactly where its world object projects: x = 960 × NDC and y = 540 × NDC, in
1920×1080 pixels centred on the screen. The code that writes it was caught. Prompts are solved; drawing them in the world in VR comes
next.

**This round: enemy health bars.** They aren't placed like the prompts, or f57 would have found them. This build looks for them two ways.

**1. The quick check (automatic, no key).** The game's routine that places objects (the one that writes the prompts) is hooked. Every 10 s
the log lists every UI object it placed near an enemy's head. If the health bars are placed that way, their type shows up here just from
fighting.

**2. The health-bar run (Ctrl + ])**, in case the quick check finds nothing.
- A health bar must know its enemy, so it keeps a pointer to the enemy's object. The run finds every pointer to the nearest 6 enemies in
  memory.
- It then watches the memory around each pointer for 24 s while the enemies move on screen. Any number there that moves in step with an
  enemy's head on screen is the bar's position, whatever units the game uses. The run works out the units itself and catches the code that
  writes it.

**How it was checked.** Both checks were tested against a simulated game: a health bar stored in a different unit (twips) next to its
enemy pointer. Both found it and got its units right. The whole simulated test passed, 26 of 26 checks.

## Setup (already done)
- `xinput1_4.dll` 0.19.47 and `GoTVR\GoTVRHost.exe` 0.15.11 are installed.
- `GoTVR\gotvr.ini` has `play_mode=flat`. Set it back to `play_mode=vr` (or ask Claude) before the next headset session.

## Steps
1. Get into a fight with **several enemies whose health bars are showing**, within about 25 m. Fight normally for at least 10 seconds;
   that alone runs the quick check.
2. Press **Ctrl + ]** once. You'll hear **one beep**.
3. **The scan.** The game keeps running normally. It searches memory for pointers to the enemies. Expect about 35 seconds: the prompt
   run's scan read the same amount of memory in 35 s. You'll hear a **short tick every 5 s**. Keep fighting, and keep the enemies alive.
4. **Two beeps.** Sampling starts and lasts **24 seconds**. Keep the enemies on screen and **make them move across it**: circle them, back
   off and let them chase you, turn the camera. Don't kill them all.
5. It then watches the best match for 2 seconds.
6. **Three beeps**: finished. Quit the game or just tell Claude.

The results are logged as the run goes, with a halfway result at 12 s into the sampling, so quitting early still leaves what was measured.

## Sounds
| Sound | Meaning |
|---|---|
| One beep | Started (scanning) |
| Short tick every 5 s | Still working |
| Two beeps | Scan done: keep the enemies moving on screen for 24 s |
| Three beeps | Finished |
| One low beep right after the key | No living enemy within 25 m. Get into the fight and press Ctrl + ] again. |
| Two low beeps when you press a key | A run is already going; this press does nothing. |

## What Claude reads in the log
- `WORLD UI: canvas objects near an enemy's head ...`: the quick check, every 10 s. `WORLD UI: no canvas object near any ...` means the
  bars aren't placed that way.
- `HEALTH RUN` / `HEALTH FIT #n`: every number that followed an enemy's head, its formula, and where it sits. A `PAIR` is an x and a y side
  by side.
- `WIDGET WATCH writer`: the code that writes the bar's position.
- `WORLD UI: prompt ... error x px`: the live prompt check, logged when a prompt shows and every 10 s while it's up. It should stay within
  a pixel or two.

---

## Earlier: the prompt run (Ctrl + [, done in f58)
**What f57 found.** The game's own prompt objects:
- `CUiPrompt`: the on-screen element. 2 of them were on screen during the fight, each with a 2D position.
- The world objects that prompts belong to: 251 `CPromptSite`, 415 `CInteract` and 15 `CSharedInteract`. Each stores its world position
  in the same place.

One run covers every kind of pickup and grapple prompt.

**What this run does.** It finds which world object each on-screen prompt follows and how its screen position is computed from it. Then
it finds the game code that writes that position, which is what gets hooked to draw prompts in the world in VR. This build changes no
gameplay; it only logs.

**How it was checked.** The run was tested against a simulated game: a prompt site, an on-screen prompt placed from it, and a turning
camera. It matched the prompt to its site with the right screen scale, and caught the code that writes it, with its call stack. All 9
checks passed.

## Setup (already done)
- `xinput1_4.dll` 0.19.46 is installed.
- `GoTVR\gotvr.ini` has `play_mode=flat`. Set it back to `play_mode=vr` (or ask Claude) before the next headset session.

## Steps
1. Stand where a **pickup prompt** shows: supplies, a flower, loot on a body, anything you can pick up. A grapple prompt works too. You
   don't need an enemy. Stay there with the prompt showing until the end.
2. Press **Ctrl + [** once. You'll hear **one beep**.
3. **The scan.** The game keeps running normally; nothing freezes or stutters. It searches memory for the prompt objects. This may take
   up to about 40 seconds (not yet measured in the real game). You'll hear a **short tick every 5 s** while it works. Keep the prompt on
   screen.
4. **Two beeps.** Sampling starts and lasts **24 seconds**. Keep the prompt on screen, and **turn the camera slowly left and right and
   step around it**, so the prompt moves across the screen. The ticks continue every 5 s.
5. After sampling it watches the prompt's position for up to 6 seconds; just keep standing there.
6. **Three beeps**: finished. Quit the game or just tell Claude.

The total is about a minute. The results are written to the log as the run goes: each sample, a halfway match at 12 s and the final
match. Quitting early still leaves what was measured.

## Sounds
| Sound | Meaning |
|---|---|
| One beep | Started (scanning) |
| Short tick every 5 s | Still working |
| Two beeps | Scan done: turn the camera for 24 s |
| Three beeps | Finished |
| One low beep after the scan | No on-screen prompt was found. Stand where a prompt shows and press Ctrl + [ again. |
| Two low beeps when you press Ctrl + [ | A run is already going; this press does nothing. |

## What Claude reads in the log
- `PROMPT RUN`: the scan's progress and how many prompt objects it found.
- `PROMPT #n ...`: each on-screen prompt's memory, with every linked game object named by its type.
- `PROMPT SAMPLE`: the prompt's 2D position whenever it changed.
- `PROMPT FIT ... <== MATCH`: the world object the prompt follows, and the formula from its projected position to the screen position.
- `WIDGET WATCH writer`: the game code that writes the prompt's position, with its call stack.

## Next round
Hook that code and draw the prompts in the world in VR.
