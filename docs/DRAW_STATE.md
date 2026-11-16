# The game's sword draw state (research notes)

Goal: draw the katana in VR without the game's draw animation and without the drawn stance's forced facing, while keeping what the
game needs a drawn sword for. That is mainly the block / parry outcome: in session 18, blocks went through while the game's sword was
away.

## Found so far (flat rounds 9-10, 0.18.93-0.18.94; Ghidra)

- **Sword state from the pose:** joint 637 (the game's drawn sword) is parked at a fixed spot in the model frame while sheathed. In flat,
  |637 - 591| is 95-96 cm parked and 84-85 cm in the drawn stance.
- **Fields that differ between drawn and sheathed** (DSCAN; a stable list after 6 draws / 4 sheathes):
  - **The tag list.** The character keeps a linked list of tag sources at `+0x16C0`.
    - Each source holds a sorted int array (`+0x30` data, `+0x38` count) and its owner (`+0x28`).
    - The list has a version at `+0x16D0`. The merged, sorted, unique tags are at `+0x16D8` (count `+0x16E0`), rebuilt by 0xACB960 when
      the version changes.
    - **Tag 0xCB (203) is in the merged list only while the sword is drawn** (sheathed: 3 tags; drawn: 4).
    - The head source holds 1 tag sheathed and 2 drawn, so the drawn sword is one more tag on one source.
  - **The tag functions.**
    - Add: 0xACB640 `AddTag(source, tag)` (sorted insert; -1 = none; bumps the owner's version).
    - Remove: 0xACD780 `RemoveTag(source, tag)`.
    - The character's own source is at `+0x16F8`. Its callers set tags from character fields: health not full = 0x75, a state enum at
      `+0x3E84` through 0xA2EB00, a level at `+0x3EE0`. 0xCB0950 adds an asset's tag list to a source.
  - **A flag bit at `[hero+0x48]+0xB38` / `[hero+0xB8]+0x138`** (0 -> 0x80 at the draw):
    - Written by 0xB35C20, a generic bit-set setter: a u64 bit array at +0x88 with a timestamp per bit.
    - Called from the interaction update 0x87AE00 when an action starts. The flag index comes from the character `+0x330`, on the
      character's component type 0xC (0x92D820).
    - The draw is an interaction (Jin's interaction states 0 -> 1 -> 4 -> 5 -> -1 in GTR STATE).
  - **Interaction slots** `[hero+0x9C8]+0x1A0..0x3C4`: -1 / 0 sheathed, a handle 0x3ED drawn, written by 0xB1F03B (from 0x87BB23) and
    0xB20E6F.
- **Who adds tag 0xCB:** not caught yet. Round 11 watches the head source's count (`[hero+0x16C0]+0x38`) first.

## Round 10 results (0.18.95)

- **F2:** adding tag 0xCB to Jin's own source (the merged list went 3 -> 4) changed nothing visible. The tag is a result of the draw,
  not its cause.
- **Block signal with the sword sheathed:** outcome 9 was taken on 109 contacts with the sword SHEATHED; drawn is not required. The
  blow itself was blocked: Jin's defence state -1 -> 0 -> 1 -> 2 at 733048421.
  - At that moment 637 left its parking spot: the game's block reaction draws the sword.
- **So:** the game's block / parry (outcome injection) and our blows (the record path) both work without the game's drawn state.
  0.18.96's `sword_no_game_draw` never draws.
  - Our blade is the sheathed model's blade (592).
  - 637 is hidden.
  - A self-draw from a block reaction is masked and put away again.

## Session 39 result: no separate blade while sheathed

- `sword_no_game_draw = 1` moved the blade joint 592: the whole sheath came out with it. The sheathed katana is one model (591 / 592 move
  sheath and blade together).
- Ghidra on the visibility bytes `[hero+0x1670]+0x2FE / 0x2FF` (rewritten each frame by 0x6A51C0 on a worker thread):
  - +0x2FE = 0xB0DA30(hero+0x9C8, 1): one of Jin's active interactions (the list at +0x40, count +0x48) has category bit 1, from the
    interaction type at owner+0x330 via 0x874EF0.
  - +0x2FF = 0xB0DAA0: the same, with its attack data active.
- So "drawn" is an ACTIVE INTERACTION (the combat stance). Its tag list (0xCB) is the head tag source, rebuilt by
  0xACDEFE / 0xACDFAB from the state machine 0xB1CF08 / 0xB1C0AF / 0xB2150E. The drawn sword's visibility follows it.
- Next: the stance interaction's own data. Its locomotion (speed) and facing are the parts to neutralise while it stays active.
  Candidates: the interaction's state flags at the per-state data 0xB2150E switches, and the facing target the stance sets.

## 0.19.0: the self-draw experiment (flat round 12)

- Hook on 0x6A51C0 (the per-frame writer of [hero+0x1670]). After it runs, F2 forces +0x2FE (mode 1), +0x2FF too (mode 2), and tag
  0xCB too (mode 3). While forced, joint 637 is placed 45 cm above 591 in the flat anim job, so a shown drawn-sword model is visible.
- Ctrl+F9: a read watch (DR RW = read/write) on [hero+0x1670]+0x2FC for 15 s. Every distinct reading instruction is logged with its
  chain, plus a summary.
- Outcomes:
  - The sword shows and the stance doesn't: VR forces the byte while the katana is out (the self-draw).
  - Both show: the byte feeds the stance too. The readers (B) then tell which code shows the model and which drives the stance, and
    the mod hooks only the model's.
  - Neither shows: the byte is downstream. Follow the readers and the interaction (category 1) directly.

## Round 12 result (0.19.0)

- Forcing +0x2FE / +0x2FF (and tag 0xCB) every frame, with 637 placed 45 cm above 591: no sword model appeared and the stance didn't
  change.
- So the drawn katana's model is not driven by the state block. With 637 parked at the model origin while sheathed, its model is not
  attached at all (rather than hidden), and the draw attaches it.
- Read watch (Ctrl+F9): game-thread readers 0x9B90F2 / 0x9C0EED read +0x2FD (a neighbour byte). One reader is outside the image.
- 0.19.1: DSCAN also covers Jin's model node (g_flatJin, 8 KB) and its pointees (8 KB each), and ranks those candidates first. The goal
  is the attachment record of the drawn katana's model and the code that writes it (DWATCH), to call or emulate it ourselves.

## Next (superseded by round 10)

1. Round 11 (flat), F2 test: add tag 0xCB on Jin's own source with the sword sheathed and watch the stance. Then use F7 to check
   whether a block is taken while sheathed.
2. Catch who adds 0xCB at a real draw: DWATCH group 1, `[hero+0x16C0]+0x38`. Its call chain should lead to the draw action's tag list
   (0xCB0950) or a state field.
3. If the tag alone makes the game act drawn (guard works) without the stance: VR keeps the game sheathed. The tag is set while the
   katana is out, and the blade in the hand is the sheathed model's sword (592 subtree) rather than 637, so there is no draw animation
   and no stance.
4. If the stance comes from the tag, then the guard comes from the tag too; look for what the block outcome actually reads.

## 0.19.5 draw events (round 15)

- Event bus 0x4E5780 = one global broadcaster (object 0x141cddd30 in the image): `bus(obj, id, args)` calls every listener subscribed to `id`. Args = up to 8 16-byte variants (constructed by 0x4E38D0 / copied by 0x4E2270, freed by 0x4E3FF0), count at +0x80. Example: the hero's stance-like field +0x3EE0 change (0x69EB70) broadcasts 0x3A with (hero, old, new).
- Flat 0.19.5 logs every bus event from -2500 to +700 ms around the frame the drawn-sword joint (637) leaves / returns to its park spot, and keeps the rare ones (8 or fewer in the window) up to +100 ms as candidates. Ctrl+F4 re-broadcasts the next candidate with a copy of its arguments, from the thread that first sent it (or any after 400 ms), after checking every pointer-looking argument is still readable.
- Expectation: the bus is a notification channel, so a re-sent event most likely only reaches listeners (HUD, audio, script). If none draws the sword, the event order still tells which game function runs right before the sword appears.

## 0.19.5 results / 0.19.6 (round 16)

- Re-sending bus events alone did nothing (0xEC and 0x9D sent several times; 0x5C / 0xE9 were wrongly skipped by the pointer check - fixed in 0.19.6).
- 0xEC is sent by the tag functions (0xACA5A0 .. 0xACE5D0): "Jin's tags changed".
- 0x5C is sent by 0x8F7640 = Jin's controller SetMode(ctrl, mode, params); mode at ctrl+0x658, the character at ctrl+0x38, interaction manager ctrl+0x618. Sheathed = mode 1, drawn = mode 0x10. The sword appears in the hand on the exact frame mode 0x10 starts; mode 1 returns ~200 ms before the sword is back in the sheath.
- Mode 0x10 entry adds two entries to the character's state list ([hero+0x2F8], entries +0x8E8 of 0x18 bytes {id, kind, hash, ..}, count +0x8F0) with 0x9BDEF0(list, 0x10, hash, -15168): A = 0x0EBE06BC89D27CD8 (only mode 0x10), B = 0x5EB61D39D638 (also mode 0xA). Mode exit removes them with 0x9BCDC0(list, id).
- 0.19.6 logs JIN STATES whenever the list changes, and Ctrl+F4 adds A / B / both / off while sheathed (run on the controller's thread inside a bus broadcast).

## 0.19.6 results / 0.19.7 (round 17)

- The state list on [hero+0x2F8] holds ~20-36 entries with the same hashes drawn or sheathed (0x0EBE06BC89D27CD8 many times): not a drawn-sword marker. Adding A / B / both changed nothing. Dead end.
- Modes are asked for by interactions through 0x8FB720 (interaction +0xC8 = mode, +0x38 = params) -> SetMode 0x8F7640. 0.19.7 hooks SetMode (flat) to find Jin's controller and log JIN MODE changes; Ctrl+F4 sets mode 0x10 directly (no draw interaction), again = mode 0.

## 0.19.7 results (round 17) -> 0.19.8

- Setting Jin's controller to mode 0x10 ourselves: the game put it back to mode 1 in the same frame every time, sword stayed sheathed. Setting mode 0: nothing re-set it once -> T-pose. The mode follows the active interaction; it does not cause the draw.
- Real draws: mode 1 -> 16 about 0.7 s BEFORE the sword shows, and it flips 16 <-> 1 while drawn. So the controller mode is not the drawn-sword switch. Dead end; 0.19.8 retires Ctrl+F4 (JIN MODE log kept).

## 0.19.9 / 0.19.10 results -> 0.19.11

- BUS SENDER: 0xE9 is sent from 0x995887 when Jin enters mode 16, with an object of class vt 0x11F6C90; the sword shows ~0.7 s later.
- Mode 16 = the draw / sheathe ACTION (1 -> 16 at the draw press, back to 1 ~0.4 s after the sword shows; 16 again for the sheathe). While drawn Jin is in mode 1.
- 0.19.10 blocking mode 16 while drawn: sheathe still worked, run stayed the drawn-stance run. The stance locomotion is not the controller mode.
- 0.19.11: Ctrl+F4 forces the per-frame stance bytes [hero+0x1670]+0x2FE / 0x2FF / 0x2FC..0x2FF to 0 after 0x6A51C0 writes them.

## 0.19.11 result -> 0.19.12

- While drawn the game writes [hero+0x1670]+0x2FC..0x2FF = 00 01 01 01. Forcing 0x2FE, 0x2FF or all four to 0 (after 0x6A51C0, every frame) changed nothing visible: same stance run, sword kept.
- 0.19.12: Ctrl+F4 clears the drawn action flag bit 0x80 at [hero+0x48]+0xB38 / [hero+0xB8]+0x138 every frame.

## 0.19.12 result -> 0.19.13

- Clearing the drawn action flag bit every frame: no visible change.
- Diff of round 16's JIN STATES (f47): exactly one entry exists only while drawn: kind 0x10, hash 0x70676D120DA42C25. 0.19.13 hooks the state add 0x9BDEF0 (flat): Ctrl+F4 blocks that hash (and removes the existing entry); STATE ADD logs each (hash, caller) once.

## 0.19.13 result -> 0.19.14 (VR)

- Removing the drawn-only state 0x70676D120DA42C25 (it is not added through 0x9BDEF0; STATE ADD never logged it) changed nothing visible. Ruled out: controller mode, state bytes, flag bit, tag 0xCB, the drawn-only state.
- Owner: the problem is the CHEST staying locked in one direction while moving with the sword drawn, not the legs.
- 0.19.14 DRAWN CHEST SQUARE (VR render pose, fp_drawn_chest_square = 1): with the game's sword out, the chest joint (lowest common ancestor of the two clavicles) and everything above it is turned about the head's vertical so the shoulder line faces the body-follow direction; eased 0.12 s, max 75 deg, arms solved after. CHEST/s log line.
