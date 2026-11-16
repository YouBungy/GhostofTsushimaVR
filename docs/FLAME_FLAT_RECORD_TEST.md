# Way of the Flame: the flat record test (R3, "do VR blows burn") - 0.22.163

The question (WAY_OF_THE_FLAME_BRIEF.md §3.6 / §6 R3): every VR katana blow goes through the game's hit path (HitProc 0x8504D0) with a
**copy of a real hit record** saved from flat play (`cbt_rec_light` / `cbt_rec_heavy`, recorded with the blade unlit). Does a blow made
with the blade **lit** carry the fire in that record, so that the copy needs the fire field(s) while the VR blade burns? This test records
both kinds of blow in flat and names the fields that differ.

It changes nothing in the game, and it does not touch the saved records (`cbt_rec_*` and `cbt_rec_lock` stay as they are).

## 1. INI lines (GoTVR\gotvr.ini)

```
play_mode = flat
debug_flame_record = 1
; flame_record_lit_ms = 12000   (optional: how long after an ignite a blow counts as LIT; 1000 - 120000)
```
Put `play_mode = vr` and `debug_flame_record = 0` back after the session. The key only works with `play_mode = flat`; in VR it logs
"needs play_mode = flat - off".

## 2. The owner's steps (flat, pad)

1. Load a save on **Iki** with **Way of the Flame** unlocked and at least **3 Incendiary Oil**. Select Way of the Flame on the quick-fire
   wheel: hold RT (R2), D-pad right.
2. Find ordinary human enemies (bandits or Mongols, no dogs). Draw the katana.
3. **Unlit first:** land **5 light attacks** (Xbox X / PS Square) on enemies **before lighting the blade at all**. If the blade was lit
   earlier in this session, wait at least 60 s first.
4. **Light the blade:** RB (R1) with Way of the Flame selected. The pour animation plays and one oil is spent.
5. **Lit:** within **12 s** of lighting, land **3-5 light attacks**. If the fight takes longer, light it again (another oil) and keep hitting.
6. Optional second set: the same with **heavy attacks** (Y / Triangle), 3 unlit and 3 lit, after a 60 s pause with the blade out.
7. Quit the game. Send `GoTVR\gotvr.log` and `GoTVR\gotvr_flame_rec.txt`.

Light and heavy blows are kept together. A single kind (light only) gives the cleanest answer, which is why the heavy set is optional and
comes last.

## 3. What the log should show

- `FLAMEREC: ON (flat) - every real blow of Jin's on a person / dog recorded; LIT = within 12000 ms ...`
- For each blow: `FLAMEREC BLOW #n (unlit | LIT | not judged, <ms> after ignite #k): attack 0x..., composed flags 0x..., damage ..., tags,
  definition kept, message kept`, then `FLAMEREC: <u> unlit and <l> lit blow(s) kept so far ...`.
- At the ignite: `FLAMEREC: the quick-fire pressed with Way of the Flame selected ...` and/or
  `FLAMEREC: Way of the Flame oil N -> N-1 - IGNITE #k`. If neither appears, the blade is never judged lit; report it.
- Once there are 2 unlit blows and 1 lit blow, after every judged blow:
  - `FLAMEREC DIFF record | message | definition (<l> lit / <u> unlit): dwords with one value in every lit blow and in no unlit one (n):
    +0xOFF: value (unlit e.g. value)`. A `*` marks a pointer or the contact point (+0x90..+0xBF) in the record; treat those with care.
  - `FLAMEREC BITS <part>: +0xOFF: +<bits set only when lit> -<bits clear only when lit>`. These are flag bits, even where the rest of
    the dword varies.
  - `FLAMEREC TAGS: tags in every lit blow and in no unlit one`.
  - `FLAMEREC POINTERS (record): +0x48 l/L vs u/U ...`. These are pointer fields that only lit blows fill (for example a fire object at
    +0x68).
- `FLAMEREC MSG #n: a message from Jin on <enemy> that no blow of his composed - flags, damage, the blade LIT`. These are burn ticks
  applied on their own (the first 40 are logged with a hex dump in the file).
- `gotvr_flame_rec.txt` has every blow's record (0x120), message (0x120), definition (0xB0) and tags in hex, the IGNITE lines and each
  DIFF, for an offline diff.

What decides it: the record's DIFF / BITS / TAGS with **3+ lit and 4+ unlit** blows. Something that survives in every lit blow and in no
unlit one is the fire's field. Only the "lit" blows of the first ~1.5 s after the press can be wrong (the fire starts about 0.65 s after
the oil is paid). A value seen only once is a coincidence until a second lit blow repeats it.

## 4. How the result is used in VR

| Result | VR change (a later build, behind its own key, default 0 until the owner tries it) |
|---|---|
| The **record** has fire dwords / bits | While the VR blade is lit, write those values into the copy the katana sends (`recResolve`'s output, cbt_mode 2) before HitProc. This is §3.6's "copy the fire dword". |
| Only the **tags** differ | Add the lit tag(s) to the copy's tag list while lit. |
| Only the **message** differs, the record does not | The composer reads the fire from the attack side (Jin's attack component +0x60 / +0x78, or the sword's fire entity). VR blows already carry Jin's live component, so check in VR whether they already burn (R3's VR half) before changing anything. |
| Nothing differs, `FLAMEREC MSG` lines appear while lit | The burn is applied apart from the blow (the fire's own contact / an ignite). In VR, check whether the burning sword sets enemies alight by itself. If not, use the ignite at the blow (`Ignite` / `InvestIgniteEnemies` natives), per §3.6. |

"Lit" in VR is still the mod's 2.8 s window after the drag (R2 is open). The burn's real duration can be read from this test's
`ms after ignite` column: the last lit blow that still shows the fire field.

Code: `gotvr.cpp` `cbt::frec` (`tick` - the ignite from the oil count and the RB press with quick-fire 21; `onMsg` - from `noteHit`;
`onBlow` - from `hHitProc` after the game composed the blow; `dwDiff` / `bitDiff` / `tagDiff` / `classify`, pure). Quick test: `flamerec`.
