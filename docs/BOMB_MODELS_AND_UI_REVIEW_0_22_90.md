# The bombs' held models: four ways left (ranked, with the test that decides each) - and a review of the world-UI work in 0.22.89-0.22.90

Written 2026-11-01 by the second Claude thread on main `d47d518`. Read: BUGLOG 0.22.88 (the throw re-attaches slot 2 to joint 639 and ACTIVATES
its two class-258 particle children; the fuse reproduced at rest, the body not), 0.22.88b (the registry: slot 2 and 12 have ONE template each;
217 registry entries {template, slot, key}), 0.22.89 (the kunai = the Mongol throwing dagger, SetEntityAsset refId 0x34 -> a CGadget with a
class-11 model; the NPC-gadget sweep: class-11 meshes only for sabers / long bow / blowgun / war horn / dagger / gourd; the Mongol grenade is an
effect; 34 gadgets at once crashed; the war horn hangs), 0.22.89b (a class-11's mesh is bound at the entity's start), 0.22.90 (world UI; the bomb
time box spent). Online (today): nothing new on gadget / bomb assets beyond 0.22.88b's leads (the psarc tooling, the Mod Launcher / MeshHooker /
mod menu); the fextralife item pages confirm the look to match (sticky bomb: a small round bomb with a short lit cord; smoke bomb: a round
cloth-wrapped bundle; black powder bomb: a larger round bomb with a long fuse). The card stays off the table (owner).

## 0. What the kunai's success tells us, and what the bombs are not
The kunai worked because the Mongol throwing dagger exists as a **gadget with a real class-11 model child**; the game's quick-fire kunai never used
it. The bombs have no such gadget anywhere in the 217-entry registry sweep *as run* (one key per slot - see §3), and the quick-fire bomb and the
Mongol grenade are **effects** (class 9 / 221 / 257-258). But the body IS drawn in the game's own throw (u0283-0291; 0.22.88 "the bomb's dark body
seen in the game's own throw"). So something in that effect tree renders a body mesh - and there is a precedent for exactly that in this project:
**the launched kunai's class-258 stand-in is a particle system that renders the kunai MESH** (spin-blur at sweep 35, the plain kunai at sweep 0).
This engine's particle systems render meshes. The bomb body is almost certainly a **mesh particle** in one of slot 2's two class-258 systems (or
the class-221), spawned when the system is *activated*, not when it is *unhidden*.

## 1. Route 1 (first, 30 min flat): the body is a mesh particle - activate it the game's way and find which child it is
0.22.88 reproduced the fuse with `pstart 2 -1 1002` = **Ent_Unhide** on both class-258s. The game does something else at the throw's start: it calls
their **activate virtual +0x120 (0x746F50)** (and deactivates with 0x747740 at 640 / 843 ms). An unhide draws what a system already has; an activate
runs its emitters - a burst emitter that spawns one mesh particle (the body) fires only on activate. Three steps:
1. **Which child is the body:** `gfreeze 2 24 300` (the game's throw frozen with the body in the hand), then `pstart 2 <child> 1003` (hide) on each
   class-258 and the class-221 in turn, one per freeze: the one whose hide removes the dark body is the body system; the other is the fuse.
2. **Activate, not unhide, at rest:** `gjoint 2 639` + `pstart 2 <bodyChild> 1000` (0x746F50) + `eplace <gadget> 561`. Log the effect instance at the
   child's +0x150: its live particle count before / after (the fuse system should show tens, the body system 1). If the count is 1 and still nothing
   is drawn, the mesh particle is there but culled / unlit / at the wrong transform: compare the instance's transform source (the particle takes the
   emitter's world matrix - at rest the gadget's matrix is stale, which is why the fuse sat at Jin's feet without eplace; the body may read a
   *different* parent matrix - the gadget's +0x48 own transform or joint 639's world matrix - write that one too).
3. **Lifetime:** the sticky bomb's fuse "is spent" on the second freeze (0.22.88b: a one-shot effect). A burst emitter's single particle may also have
   a lifetime (the throw lasts 0.8 s + flight ~1-5 s). If the body vanishes after N s, re-activate (1001 then 1000) every N - 0.2 s while held; or find
   the instance's lifetime / age float (the +0x150 instance: a float that counts up while drawn) and hold it at 0 each tick (the `gkeep` idea on the
   particle, not on the mode).
If step 1 shows the body disappears when the **class-221** is hidden, class 221 is a mesh-effect node: dump it (`edump`) frozen vs rest - a mesh effect
has a model-instance pointer (vtable 0x12113A8, the one 0.22.89b found on class-11s) that is created on activate and freed on deactivate; the hold is
then the same activate + place.
**Why this is first:** every tool exists (`gfreeze`, `pstart` 1000-1005, `eplace`, `edump`), it uses the game's own asset, and it explains the one
unexplained fact (fuse yes, body no) with a mechanism we have already seen in this game.

## 2. Route 2 (an hour flat): the THROW gadget's modes - it may already hold the sticky / smoke bodies
Slot 12's gadget draws the black powder bomb / wind chime / firecracker **at rest, as its own model, by mode** (0.22.82-0.22.83: one template, the item
chosen inside the gadget). That template has a mode table too (slot 2's had 75). A **mode sweep** at rest tells what else it can draw:
`0xB16410(holder, 12, -1)` (GetOrCreateGadget - no THROW selection needed), Ent_Unhide, `eplace` it overhead, then `gmode 12 <m>` for every mode, 1.5 s
each, logging the pass-56 / render-item count per mode (PARTICLES/s-style) and a capture every change. If a mode draws a small round bomb or a
cloth bundle, the sticky / smoke bodies are **the THROW gadget in that mode**, held exactly as the aimed three are (gripPlace + a per-weapon grip), with
the sticky's fuse from §1 on top. Even if not, the sweep gives the three aimed bodies' modes - which makes Route 4 one line.
Risk: a mode may launch an action on Jin (mode 24 on slot 2 did) - run it on the flat Jin standing still, ACTLOG open, and stop on the first mode that
moves him (`gmode 12 0` restores).

## 3. Route 3 (20 min flat, automated): the registry sweep was one key per slot - sweep every key
0.22.88b: 217 entries {template, slot, key}; 0.22.89's sweep: "every NPC gadget slot Jin has not, **one key each**". So ~160 entries were never
instantiated. Sweep all 217 **one at a time** (create via 0xB16410(holder, slot, key); 1 s; log the children's classes and, for a class-11, its model
instance's +0x660 / a capture; release through the game's remove - never two extra gadgets on Jin at once, never slot 29 the war horn): the hang
and the 34-at-once crash were both "several at once". Look for: a round bomb (Mongol bombers' belt bombs are a gadget on the NPC; their *thrown*
grenade is the effect, the one they wear may not be), a cloth bundle, a pot, a gourd (already seen - the smoke bomb's shape is close to a wrapped
gourd), a lantern. A class-11 anywhere is a body the mod can hold exactly like the dagger (SetEntityAsset / 0xB16410 + Ent_Unhide + gripPlace).

## 4. Route 4 (fallback, half a day): the black powder bomb's body, scaled, with the sticky's fuse
If §1-3 give nothing: the sticky bomb = the **THROW gadget in the black powder bomb's mode** (its real round body), placed in the grip, plus the sticky's
own fuse effect (§1's reproduction - the glow and sparks follow the hand already). Size: test whether `Tpl_SetXform` honours a scaled matrix (rows x 0.7)
on the held dagger first - if it shrinks, the bomb is scaled to the sticky's size (~70 %); if the engine renormalises, keep 100 % (the two bombs differ
mainly in fuse length and colour). The smoke bomb = the same body unlit (no fuse), or the gourd of slot 52's other key (a wrapped bottle shape, closer
to the smoke bomb than a bomb is). Not the game's exact models, but the game's own meshes, posed by the grip, no card.

## 5. Order and time box
§1 (30 min) -> §2 (an hour) -> §3 (20 min automated) -> §4. Two sessions in all. Report after each: one capture, the counts.

## 6. Review of the world-UI work (0.22.89 / 0.22.90)
**Good, and right:**
- (A) the VR allow-list in `note()` and (B) 16 elements with the game's UI before the mod's indicators are exactly the two fixes; the shared block /
  host version bump (v29 / 0.18.18) refuses the old host cleanly; the counters (`WUI CHAIN/10s`, `WORLD UI HB`) make the next VR log decisive.
- The shop icon's anchor is **measured, not guessed**: CMapIconMarker +0x7F8 -> CWaypoint (+0x1A8 the character, +0x1C0 the site); the 40 cm fit over
  five windows at 0-1 px is as good as the prompt run's; the character-first / site-fallback order follows from the fit's distance dependence. The
  INI rows (kinds 12-15 on existing rules) are the table I asked for, done more simply.
**Six things to fix or watch (small):**
1. **Markers with neither a character nor a site stay on the HUD** (`assocAnchor(11)` returns false): quest objectives, waypoints and map pins are the
   same class (59) with a CWaypoint that has no +0x1A8 / +0x1C0. Add the third fallback: the **CWaypoint's own world position** (find its +0x180-style
   field in the next flat session with an objective on screen: the field whose projection lands on the icon), clamped to `world_ui_icon_max_m` along
   its ray from the head so a 300 m objective sits at 60 m, readable, in the right direction.
2. **Edge-clamped icons.** When the merchant is off-screen the game clamps the icon to the screen edge (|x| ~ 900-960) and may draw an edge-arrow
   glyph; the canvas filter passes it and the quad goes to the merchant's true position - right for VR, but the cut rect then carries the arrow glyph.
   Read the marker's clamped flag if it has one (a byte that flips when the icon hits the edge - `ediff` of the marker on-screen vs clamped), and skip the
   element while clamped (the merchant is not in view anyway).
3. **The layer budget on Virtual Desktop.** 16 elements + the HUD panel + wrist + gauge + fx + overlay: the quad loop stops at `nLayers + 4 < maxLayers`
   and the DROP bucket counts it only on frames where nothing is shown. Log VD's `system: ... (at most N layers)` once from the next headset log; if N
   is 16, bars beyond ~9 are silently dropped - the fix then is to pack far / small elements into ONE quad layer (a second "world sheet" drawn by the
   host per element into a shared image... no: simpler, drop the farthest bars first, nearest kept; they are sorted by kind only today).
4. **Icons on the wrong merchant.** `iconChar` takes +0x1A8 without checking it is the registered character the fit matched (any class 14-16 pointer
   passes). Fine for shops; for an ally marker the pointer may be the quest-giver. Log the character's class + distance in `WORLD UI ICON ANCHOR` once.
5. **`headTopCm` fallback 175** for a character without a readable skeleton: a merchant sitting at a stall puts the icon 40 cm over a *standing* head;
   the game's icon sits over the actual head. Minor; the fit was on a standing merchant - watch it in the headset.
6. **The census's widened window is built, not installed** - install it with the next flat session (one village + one fight + one objective) and paste
   the `WORLD UI CENSUS/10s` lines: they are the list of the next rows.
**Kunai (0.22.89):** correct and safe (one NPC gadget, joint -1, survives throws / autosaves). Two notes: keep the "do not put other NPC gadgets on Jin"
rule in code (refuse a second SetEntityAsset while one is live), and the stand-in is now never drawn in that hand - the left-hand take should get the
same dagger (if two daggers are needed at once, two refIds / keys of slot 52, else move the one dagger to the hand that holds).

## 7. For the owner - paste to the main thread
> Read `docs/BOMB_MODELS_AND_UI_REVIEW_0_22_90.md`. Bombs: the body is almost certainly a MESH PARTICLE in one of slot 2's class-258 systems (this
> engine renders meshes from particle systems - the kunai's spin-blur stand-in is one) spawned on ACTIVATE (0x746F50, `pstart ... 1000`), not on
> Ent_Unhide (1002, which only drew the fuse). (1) In `gfreeze 2 24 300`, hide each class-258 / the class-221 in turn (1003) to see which child is the
> body; then at rest `gjoint 2 639` + activate THAT child (1000) + `eplace`, logging the instance's (+0x150) particle count; re-activate before its
> lifetime ends. (2) Mode sweep of the THROW gadget (0xB16410(holder,12,-1), unhide, eplace, `gmode 12 m` for every mode, render-item count per mode):
> it may already hold sticky / smoke bodies. (3) The registry sweep was one key per slot - sweep all 217 entries one at a time (never two extra
> gadgets, never slot 29) for class-11 children. (4) Fallback: the THROW gadget in the black powder bomb's mode as the sticky's body (test whether
> Tpl_SetXform honours a 0.7 scale on the dagger) plus the sticky's fuse; the gourd for the smoke bomb. UI 0.22.90 is right; fix: a third icon
> fallback on the CWaypoint's own position (objectives / waypoints have no character or site), skip edge-clamped icons, check VD's maxLayerCount
> against 16 elements (drop the farthest bars first), install the widened census and paste its lines.
