# S2 - "leaves in one eye only": the simulator test (0.22.163)

Owner: "the particles in one eye is more like leaves and such". Evidence before this build (BUGLOG "AFW quality research pass + S2 census",
0.22.162 PEDIFF/10s): in alternate-eye (AER, frozen right tick), with symmetric eye frustums, every pass's item count matches between the
eyes except renderer type **vtable 0x120E940** (passes 9 / 21 / 42 / 43 / 45). The right eye puts about a third to a half of its items into
**pass 44** (and 6) instead of **45** (and 9). The left eye never uses pass 44. The bulk mesh renderer **0x121D968** shows the same 9 -> 6
shift: pass 9 left > right by about 8 %, pass 6 right > left.

All of this is research. Every key is off by default, and nothing changes unless a key is set.

## 1. What is already known (offline, from the exe; checked by the quick test `s2lv`)

- **No RTTI.** The game's own classes have no MSVC RTTI. Only 127 Nixxes / std classes have it (`re/out/vtables.json`). The test still
  tries RTTI first (vtable[-1] -> CompleteObjectLocator -> TypeDescriptor + 0x10, every read guarded by `readable()`). For the game's
  classes it then logs the **reflection type** instead: slot 11 is `mov eax, id; ret`, slot 10 is `lea rax, [type block]; ret`, slot 1 is
  init and slot 8 is draw.

  | vtable | type id | draw (slot 8) | notes |
  |---|---|---|---|
  | 0x120E940 | 0x4E2 | 0x9A5C90 | object 0x268 bytes. Material-mode renderer, derived from 0x121D968 (its draw ends in 0xAB1D30). |
  | 0x121D968 | 0x4D4 | 0xAB1D30 | the base mesh renderer (the bulk of passes 6 / 9 / 10) |
  | 0x113FF98 | 0x4D1 | 0x7E8AD0 | passes 1 / 3 |
  | 0x121DB70 | 0x4DC | 0xAB12D0 | the glow / particle batch class (the throw landing ring, 0.22.110) |
  | 0x11363B0 | 0x537 | 0x7425E0 | the particle-system renderer (beside psys alloc 0x7431A0). Equal in both eyes in the forest. |
  | 0x112FBA8 | 0x507 | 0x6E5780 | the UI 3D-item class (the throw arc) |

- **Where the pass comes from.** Init (slot 1, 0x9A7C40) sets the object's **base pass at obj+0x1C0** from its material's mode at
  `*(obj+0x10)+0xEC`:

  | material mode | base pass |
  |---|---|
  | 0 or 4 | 6 |
  | 0x11 or 0x12 | 9 |
  | 1 | 21 |
  | 2 | 42 |
  | 0x10 | 43 |
  | **9** | **44** |
  | **10** | **45** |
  | 0xB | 20 |
  | 0x1D | 27 |

  The base class init (0xAB2B60) promotes pass 6 objects to **9** when a property at obj+0x188 holds (a per-object, init-time property).
  So a pass-44 item is an object whose base pass is 44 (material mode 9), and a pass-6 item is a "non-promoted" one. These are
  init-time properties, not per-eye choices.
- **Working hypothesis (H-LOD), to be confirmed by the test.** The right eye draws **other object instances** than the left: another LOD /
  variant of the same trees and foliage. The left eye draws the animated near variant (pass 9 + leaf cards in pass 45). The right eye
  (frozen tick) draws a static variant (pass 6 + pass 44). If so, the leaves that move in one eye are a LOD / variant pick that differs on
  the frozen tick, not a particle simulation problem. That would fit "more like leaves" and the clock tests that changed nothing
  (BUGLOG S2 readings 1 and 2).
- **Pass 44 vs 45 state.** 0x616370 / 0x615760 (pass 44) binds no target of its own: it draws into pass 42's colour target with the
  stencil ref from ctx+0x2940+0x24. 0x6164C0 / 0x615820 (pass 45) binds 0x143384C88 and then the main colour with its viewport / scissor.

## 2. What to run (simulator, forest save, no navigation)

gotvr.ini (stereo as in the earlier S2 runs):
```
vr_afw = 0
vr_same_frame = 0
xr_symmetric_fov = 1
debug_s2_leaves = 1
; debug_s2_vt = 120e940        (default; the class to probe, hex vtable RVA)
; s2_right_pass44 = 0          (default; the research switch, section 4)
```
`debug_s2_leaves = 1` turns the census on too (PEDIFF / PEDETAIL / PARTICLES keep logging).

Live, without a restart: `GoTVR\near.txt` lines `s2lv 0|1`, `s2p44 0|1|2`, `s2vt <hex>`. The file is read every second, and a change is
logged once.

Run order, about 6 minutes in all:
1. 90 s with `s2p44 0`: the baseline, 9 windows of S2LV/10s.
2. 60 s with `s2p44 1`: the right eye's pass 44 left out (diagnostic).
3. 60 s with `s2p44 2`: the right eye's pass-44 items drawn with pass 45 (the fix candidate).
4. 60 s with `s2p44 0` and `s2vt 121d968`: the bulk class's 9 -> 6 shift. Its layout shares obj+0x10 / +0x1C0 with 0x120E940 (the base
   class). Read the base pass and object pointers. Ignore the material-mode column there.
5. Optional: a capture of both eyes (the capture tool) at steps 1 and 3, to get an L / R difference image of the foliage.

## 3. The log lines that decide it

- `S2LV: leaves test ON ...` at start. `S2LV CLASS vt 0x...: no RTTI (...) | reflection type id 0x4e2, ...` once for each of PEDIFF's top
  types. This is (a).
- `S2LV/10s: class vt 0x120e940 (...) - items left N right N ... | switch ...: pass 44 left out N, pass 45 widened N (N items), not only
  the class N, not next to pass 45 N, no pass-45 items N`.
- `S2LV/10s <eye> eye pass P: K object(s) | <obj> xN base B mat M +1C ... +1B8 ... +158 ... +210 ... +224/5 a/b key ... (left eye: pass
  45)`. These are the objects per eye and pass. The parenthesis lists the passes where the **other** eye drew the same object pointer.
- **`S2LV VERDICT pass 44 (right) vs 45 (left)`**: the right eye's pass-44 objects, split into **SAME** objects (the left eye draws them in
  pass 45) and objects **NEVER** in the left eye's pass 45. It also gives their base pass (obj+0x1C0) and material mode. The same line
  for `pass 6 (right) vs 9 (left)`.
- `S2LV REC right p44 ...`, `S2LV REC <same object in the left eye's pass | another object ...> 45 ...` and **`S2LV RECDIFF`**: the render
  record's first 0x80 bytes, the key XOR and the object fields side by side. This is (b).

How to read the verdict:

| Verdict | Meaning | Next |
|---|---|---|
| mostly **NEVER**, base 44 / mode 9 (and 6 / not promoted) | H-LOD: the right eye draws other instances (LOD / variant) | Compare the record fields (LOD index, fade). Look at the frozen tick's LOD / variant pick (the Vis_ObjectFade stamp path 0xB004D0 and the LOD selection with the right camera). The fix is a per-eye LOD pick from the same tick, not a pass move. |
| mostly **SAME**, base 45 | one object, per-eye pass decision in the key builder | RECDIFF / key XOR show which bits differ. The pass-move switch (mode 2) is then a real fix candidate. |
| **SAME** but base 44 on the right | the object's material re-inits between the ticks (mode 9 <-> 10) | Find who re-runs init (slot 1) on the frozen tick. |

The switch steps (2 and 3 in section 2):
- `s2p44 1`. Leaves the right eye with **fewer** visible leaves: pass 44 does draw them, visibly, and the problem is elsewhere (the
  picture or LOD). **No visible change**: pass 44's items were not showing anyway, so the missing right-eye leaves are those items.
- `s2p44 2`. The leaves **come back** in the right eye: drawing them with pass 45's state is a working (crude) fix. Also check
  `S2LV/10s ... pass 45 widened N` > 0 and `not next to pass 45` = 0. **Nothing comes back** and widened > 0: pass 45's shaders do not draw
  mode-9 materials, so the fix has to be the right instances (H-LOD), not the pass.
- Watch for the first 6 `S2LV SWITCH` lines: they log pass 44 / 45's ranges and the decision.

## 4. The research switch (c): `s2_right_pass44` (default 0)

It acts only on the **right eye's** render of the main view (alternate-eye or same-frame right render), in passes 44 / 45, and only when
every item in pass 44 is of the probed class.
- `1`: pass 44's body is left out (counted as `pass 44 left out`).
- `2`: only when pass 44's range ends where pass 45's begins and pass 45 has items of its own (so its body surely runs). For that call,
  pass 45's body starts at pass 44's first item, so pass 44's items are drawn first with pass 45's state, and pass 44's body is left out.
  The range is put back right after the body (the body copies it into its chunks at its start; `PassBody 0x9B55D0`). If the conditions
  fail, it does what the game does (counted: not only the class / not next to pass 45 / no pass-45 items).

Risk: mode 2 draws mode-9 materials in pass 45. What the game does with a material that has no pass-45 shader variant is unknown: it may
skip the draw or use a wrong shader. The switch has not run in the game yet, so use it in the simulator first. Mode 1 only leaves out a
body, the same as the existing pass-mask skips.

## 5. Headset checklist for the owner (alternate-eye, AFW off)

Stand still in the forest (or the village) for each item and **close one eye at a time** (about 3 s each eye), then the other:
1. **Falling leaves** (trees in the wind, the golden forest): the same number of drifting leaves in each eye? Do the leaves on the
   branches sway in both eyes, or in one only?
2. **Embers** (a campfire, braziers): sparks rising in both eyes?
3. **Fireflies / pollen / dust motes** (night fields, sunbeams): the same density in each eye?
4. **Smoke puffs** (chimneys, a campfire, a smoke bomb): the puffs in both eyes, the same shape?
5. Note for each: "both", "left only", "right only", "fewer on the right".

Then repeat items 1 and 4 with `s2_right_pass44 = 2` (gotvr.ini, or near.txt `s2p44 2`) and report whether the right eye changed.

Code: `gotvr.cpp` `r1::s2` (`clsName`, `note`, `verdict`, `decide`, `atBody`, `log10s`), `hPassBody` (the switch), `peAll` (the probe),
`peAllLog` (S2LV CLASS). Quick test: `s2lv`.
