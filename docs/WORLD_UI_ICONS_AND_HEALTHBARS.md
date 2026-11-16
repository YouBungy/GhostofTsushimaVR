# World-space UI: why the health bars stopped, the shop icons (class found), and the path for every other HUD icon

Written 2026-11-01 by the second Claude thread. Read: `wui::` (gotvr.cpp L15310-15526: `note`, `install`, `tick`, `enemyOf`, `assocAnchor`,
`publish`), host.cpp L560-665 and L872-890 (the UI pick, the element set, WUI DROP, the quad layers), the UI publish site (L14239-14245),
`cbt::reg` (L5619-5660), BUGLOG 0.19.47-0.19.55, 0.22.49, 0.22.52, 0.22.54, 0.22.80, the roadmap's "Shop icons in world space" entry, the owner's
gotvr.ini, and today's flat log (0.22.88, 10 min in a village). References: UEVR's and REFramework's UI-to-world handling, UE's world-space
`UWidgetComponent` name plates, OpenXR quad layers (`XrCompositionLayerQuad`, `maxLayerCount`) - the design here is already the right one
(a quad per element at its world anchor, facing the head, cut out of the HUD); what is left is plumbing.

**The one thing I could not do:** the last headset session's `gotvr.log` / `host.log` are not on disk (the game folder holds today's flat
session and two simulator host logs). §1.3 says exactly which four lines of the next VR log settle the health bars in two minutes - please
send those logs to the main thread with this doc.

## 0. The pipeline, with the counter that proves each gate

```
game: 0x93F8D0 places a UI object on the canvas  -> wui::note(): canvas filter (z==0, |x|<=1100, |y|<=700)      [WORLD UI/10s: "health-bar objects seen ... (off the canvas filter N)"]
      -> the 1024-slot "seen" table (16 probes, stale slots reclaimed after 2 s)                                 ["UI objects with no table slot N, stale slots taken over N"]
game DLL, at every UI image publish: wui::publish(k, frame)
      -> candidates = seen slots refreshed in the last 150 ms with a known class (prompt / health / awareness)  ["offered for placing N"  = nHbCand]
      -> anchor: health / awareness -> enemyOf() (CStepMarker +0x38 -> +0x8E0, or a pointer walk) -> an ALIVE cbt::reg character
                                                                                                                 ["enemy links found N, searches with none N"; "bars / markers left on the HUD N"]
      -> wmap::toLocal (room frame), 0.3-60 m from the head, pose valid                                           [nNoMap - NOT logged today]
      -> at most 8 elements per set: bow (4) and the ghost-weapon arc (7!) are put in FIRST                        [not logged]
      -> WuiSet[k] = {frame, n, e[]}                                                                              ["N element placements"]
host, per headset frame: the newest complete UI image (uiPick) -> its WuiSet must carry the SAME frame -> acquire the world-UI swapchain
      -> copy each rect from the keyed HUD image, clear it from the panel -> one XrCompositionLayerQuad per element while nLayers + 4 < maxLayers
                                                                              ["world-space UI: N elements shown over F frames" / "WUI DROP/10s: ..."]
```
Every gate but two (`nNoMap`, the 8-cap) has a counter today. §1.4 adds those two and one line that prints the whole chain.

## 1. The health bars

### 1.1 What the history proves
- They worked in VR at 0.19.50-0.19.55 era (anchored by the CStepMarker link). The owner reported them gone at u0247 (0.22.47).
- u0247: `offered for placing 0` - no health-bar object ever reached the candidate list, though the class was found and the objects went through
  the position routine. u0251: 565-1024 health-bar placements per 10 s seen, 2-76 off the canvas, **0 offered**.
- 0.22.52 found why: the seen table never gave a slot back, so after a few minutes every probe run was full of dead objects (`nFull`). The reclaim
  was added, with the two counters - **and no VR log since has been read for them.** So "stopped showing" is either (a) the 0.22.52 fix did not
  cure it (the table is still too small for what is put in it - §1.2 A), or (b) something after it (§1.2 B / C).

### 1.2 The three suspects, in order of likelihood, each with its code reason
**A. The seen table is a census of EVERY canvas object, and the bars compete with all of them.** `note()` tables every object the position routine
places on the canvas - every HUD glyph, menu widget, map icon, prompt, text block - not only the three classes `publish()` can use. The flat
research (the "canvas objects near an enemy's head" census) needs that; VR does not. With 1024 slots, 16 probes and a 2 s stale window, a HUD
with a few hundred live canvas objects plus churn (the game recreates UI objects constantly: u0251 saw ~100 health-bar *placements a second*, many
of them new objects) keeps the probe runs full in bursts; a bar whose insert fails is simply never a candidate, and `nFull` ticks. The 0.22.52
reclaim only helps once a slot is 2 s stale; a hot table never goes stale. **Fix (regardless of what the log says):** in VR (`!g_playFlat`),
`note()` tables only objects whose vtable is one of the known UI classes (prompt / health / awareness / the map icon of §2) and only *counts* the
rest; the flat census path stays as is. The table then holds tens of objects, never fills, and the reclaim becomes moot. Ten lines.

**B. The 8-element cap, filled first by the bow and the arc (0.22.80 / 0.19.60).** `publish()` writes the bow's 4 elements (reticle, ammo, two
0.5 mm "cut" quads) and the ghost-weapon arc's **7** (5 dots, the landing marker, the hidden reticle cut) *before* the prompts / bars loop, which
runs `while n < 8`. With the free hand raised in a fight (exactly when you look at an enemy with a bar) at most ONE bar can be published; with the
bow drawn, four. This did not exist when the bars last worked. **Fix:** `GvShared::Wui e[16]` (shared block version bump, host `wuiE[16]`,
`wq2[16]`), and the order prompts -> health bars -> awareness -> arc -> bow cuts, so the game's own UI never loses to our indicators.

**C. Host-side: the element set's frame must equal the UI image's frame, and the quads need layers.** In AFW (the owner's mode: `vr_afw=1`) the
UI image is published every tick and picked by newest frame; `WuiSet[k].frame == uiPick.frame` holds because `publish` runs right before the UI
slot is written with the same `frame`. The quad loop needs `nLayers + 4 < g_maxLayers` (16 on the simulator; Virtual Desktop's own count is in
the host log's `system: ... (at most N layers)` line) and `layerOk && !theatre && everReleased`. Each of these has a WUI DROP bucket; the host
also prints `world-space UI: N elements shown` every 10 s when anything is shown. If the game log says "N element placements" and the host log
has neither line, the host never saw a set with `n > 0` for a frame it showed - then the frame match is the suspect (log `fr` vs `uiPick.frame` on
the first mismatch).

Not suspects: `cbt::reg` and `alive()` (the parry / lunge code uses them every tick and works); the CStepMarker link (`0x6ED450` offsets, unchanged
build); `wmap` (the prompts and the arc use it); `world_ui*` in the owner's INI (all on, rects default).

### 1.3 Two-minute diagnosis from the next VR log (send both logs to the main thread)
In `gotvr.log`, the two `WORLD UI/10s` lines during a fight; in `host.log`, `world-space UI: ... shown` and `WUI DROP/10s`:
| Reading | Cause | Fix |
|---|---|---|
| `health-bar objects seen N>0 ... offered for placing 0`, `UI objects with no table slot > 0` | A (table full) | §1.2 A |
| `offered N>0`, `enemy links found 0, searches with none N` | the CStepMarker link path broke (class 57 id / +0x8E0) | re-check `wscan::objClass(mk) == 57` and the `+0x8E0` read with one `edump` of a live bar's +0x38 object |
| `offered N>0`, links found, `element placements` small (0-1) while the free hand is up / bow drawn | B (8-cap) | §1.2 B |
| `element placements N>0`, host: no `world-space UI` line, `WUI DROP ... element set for another UI frame N` | C (frame match) | log `fr` / `uiPick.frame`; publish the set for the UI frame the host will pick (the DLL already does - find which publish is skipped) |
| `element placements N>0`, host `WUI DROP ... layers N` | layer budget (Virtual Desktop's `maxLayerCount`) | put all world-UI elements in ONE quad layer per element *only up to the budget*, bars first; or merge the arc's dots into the UI image as drawn pixels (one quad) |
| `element placements N>0`, host `world-space UI: N shown` | they ARE shown - then they are mis-placed (behind the enemy, inside its head, off to a side) | the owner's video + `world_ui_health_above_cm`; check `headTopCm` (175 fallback when no skeleton: a mounted / crawling enemy sits lower) |
| `health-bar objects seen 0` all fight | the game is not drawing them (flat: are they on?) or the class vtable moved | the `WORLD UI: ON ... health bars on` line at start says the class was verified |

### 1.4 Instrumentation to add with the fixes (tiny)
- `nNoMap` and "capped at 8" counters into the second WORLD UI/10s line; and a once-per-10 s `WUI CHAIN/10s: seen H, offered H, linked H, mapped H,
  published H (of n total), host shown S` built from the shared block (`S->hostWui` is already there) - the whole chain in one line.
- In VR only, the first health-bar candidate per 10 s: its canvas pos, slot age, link result, room anchor and distance - one line.

## 2. The shop icons: the class is found - today
Today's flat log (0.22.88, Jin standing in a village for 10 min) has the quick check firing every 10 s with ONE class:
`WORLD UI: canvas objects near an enemy's head ... CMapIconMarker (vt rva 0x1132558, 0000048c28f40a00) x80 at -33 +24`
- the same object all session, 8 checks a second, 24 canvas px above the 170 cm point of a registered (non-hostile) character: an icon ~1.9-2.0 m up
  over an NPC's head, exactly where the game draws a merchant's / point of interest's icon. (`cbt::reg` registers friendly characters too - that is
  the "enemy" here.) Confirm with one look at that session: was Jin beside a merchant / trapper / swordsmith? If so this IS the shop icon class.
- `CMapIconMarker` is placed on the canvas by the same 0x93F8D0 routine the bars use -> the existing pipeline takes it as **kind 11** with one new
  anchor rule and one rect. No new render path.

### 2.1 Its anchor (one flat session beside two merchants, 20 min)
A map-icon marker points at the thing it marks, as the health bar's CStepMarker points at its CStep. Two ways to find the pointer, run both:
1. **Pointer walk, like `enemyOf`, but against ALL registered characters (hostile or not) and the nearby prompt sites / interactables (classes 205-208):**
   read the marker's first 0x1000 bytes, then each pointer one level down (0x400 deep), and report the first offset whose target is a character or site
   whose root (+ 170 cm) projects within 40 px of the marker's canvas position (flat: `wscan::proj` is right in flat). Log `(via1, via2, class)`. If the
   marker points at a **map icon object** (a CMapIcon / CPointOfInterest with its own +0x180 world position) rather than the NPC, that object's +0x180 IS
   the anchor - log its class and position too, and whether it projects onto the icon.
2. **The flat fit** the prompt run used (Ctrl+[, `wscan`): add class `CMapIconMarker` (id from vtable slot 4) to `clsId[]`; the 24 s fit matches its canvas
   position to a world object within 40 m; the match's object and the `WIDGET WATCH writer` stack name the owner object.
Expected: the marker keeps a pointer (likely at a low offset like the bars' +0x38) to a map-icon object that carries the NPC / shop position; then
`assocAnchor(kind 11)` = that object's +0x180 (or the NPC's root) + `world_ui_icon_above_cm` (default 40), no projection at all in VR.

### 2.2 The rule in VR (an hour after 2.1)
- `vtMapIcon = vtOf(0x1132558, <id>)`; kind 11 in `note()` (the VR allow-list of §1.2 A), in `publish()`'s candidate loop (after prompts / bars / markers),
  `assocAnchor(11)` per 2.1; INI: `world_ui_icons 1`, `world_ui_icon_rect -40 -40 80 80` (measure the icon's size in the HUD image: `uidump` of the panel
  beside a merchant gives it), `world_ui_icon_above_cm 40`, `world_ui_icon_max_m 60`.
- Size: the same angle as on the HUD (the existing formula); icons far away get small as the game's do - optionally a minimum of 12 cm so a shop 40 m
  off is still readable (the game fades icons by distance itself; respect the canvas object's alpha if it has one - the host copies the keyed HUD pixels,
  so a faded icon arrives faded).
- The merchant icon is also drawn when the merchant is *behind* you (the game clamps it to the screen edge): the canvas filter already drops objects at
  the edge (`|x| > 1100`) - and in the world the quad sits at the NPC, so a behind-you icon simply is not seen; right.
- Test: the simulated world-UI test gets a kind-11 case (a marker with the pointer at the found offset, anchored above a friendly character; one with
  no pointer stays on the HUD).

## 3. Every other HUD icon: make it a table, and census the classes once
The pipeline is generic; what differs per icon is `(class vtable, class id, anchor rule, rect, height)`. Turn the three hard-coded kinds into a
table (`struct WuiClass { u32 vtRva; int id; int anchor; float rect[4]; float aboveCm; const char *name; }`), INI-overridable per row, so a new
icon is a row plus (sometimes) a new anchor rule. Anchor rules so far: PROMPT (+0x7F8 object), MARKER_ENEMY (+0x38 -> +0x8E0), MAP_ICON (§2.1),
and one generic fallback POINTER_WALK (the `enemyOf` search over characters + sites, cached per element for 3 s).

**One flat census session gives the whole list** (30 min, village + a fight + a mission objective): extend the quick check from "near an enemy
head" to a per-10 s **census of every canvas class placed**, with counts and the nearest registered character / prompt site in canvas px
(`WORLD UI CENSUS/10s: CStepHealthUi x412 (near a character 100 %), CMapIconMarker x80 (near a character 100 %), CObjectiveMarker x40 (near a
site 90 %), CUiText x1300 (near nothing), ...`). The classes that are always near a world thing are the world-space candidates; the rest is HUD.
Likely rows beyond the three: the merchant / point-of-interest icon (§2), the **quest objective marker** and its distance text (anchor: the
objective's world position - it is the one icon that should stay in the world even at 200 m, clamped to e.g. 30 m along its ray so it is not a
dot), the **guiding wind / waypoint pin**, the **companion / ally marker**, the **stealth "detected" eye** (anchored on the detecting enemy like
the awareness marker), the **interaction prompt's partner glyphs** (already prompts). The **standoff "press" prompt** and the **enemy-attack arrow
(off-screen attacker)** are head-relative by design - leave them on the HUD panel.

## 4. Order
1. **Health bars (half a day):** §1.2 A (allow-list in VR) + B (16 elements, bars before indicators) + §1.4 counters, in one build; then read the
   next VR log against §1.3. These two changes are right whatever the log says.
2. **Shop icons (a flat session + an hour):** §2.1 beside two merchants (confirm the class, find the anchor), then §2.2 kind 11.
3. **The table + census (an hour + a flat session):** §3 - after that every icon is a row.

## 5. For the owner - paste to the main thread
> Read `docs/WORLD_UI_ICONS_AND_HEALTHBARS.md`. Health bars: no VR log since 0.22.52 has been read for its counters, so first make two fixes
> that are right regardless: (A) in VR, `wui::note()` tables ONLY the known UI classes (prompt / health / awareness / map icon) - today it tables
> every canvas object, so the bars compete with the whole HUD for the 1024 slots (u0251's "0 offered" shape); (B) raise the element set to 16 and
> publish prompts -> bars -> markers BEFORE the arc's 7 and the bow's 4 (with the free hand raised, at most one bar fits today). Add nNoMap /
> capped counters and a one-line `WUI CHAIN/10s`. Then read the next VR gotvr.log (`WORLD UI/10s` x2) and host.log (`world-space UI ... shown`,
> `WUI DROP/10s`) against the table in §1.3. Shop icons: today's flat log already names the class - `CMapIconMarker` (vt rva 0x1132558) sat 24 px
> above a registered NPC's head all session. Next flat session beside two merchants: find its anchor pointer (the `enemyOf`-style walk against all
> registered characters + prompt sites, or add the class to the Ctrl+[ fit), then kind 11 with `world_ui_icon_rect` / `_above_cm`. Then turn the
> kinds into an INI table and run one census session (`WORLD UI CENSUS/10s`: every canvas class with counts and whether it sits near a character /
> site) so objective markers, waypoints and ally markers become rows, not code.
