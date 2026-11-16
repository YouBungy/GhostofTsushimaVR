# Extend the theme without redesigning it

## More settings

Reuse `tokens.json`, `theme.css`, bundled fonts, the page-header treatment, field/select/toggle patterns, category tabs, search, explanatory rows, and save bar. Add catalog entries rather than hand-building unrelated screens. Every entry needs a key, player label, category, unit/type, valid range/options, source consumer, restart/live-apply behavior, dependencies, and help text. Defaults resolve through `OWNER_REQUIREMENTS.md`; catalog examples are never defaults.

Add categories as needed: Movement & comfort, Combat, Archery & throwing, Body & hands, HUD & audio, Graphics, Runtime & system. Keep top-level category navigation scrollable/wrapping and search global. Put advanced settings behind disclosure; do not put research switches into common presets. Owner values must be represented even if they are not in the preset dropdown. Show Custom with the precise value, not the closest preset. Missing capabilities disable editing with a reason while preserving the configured value.

Use one-line explanations first, then “Learn more” for tradeoffs and units. Avoid internal implementation language in player help. Do not rewrite a raw full INI through a schema: the catalog is an editable view of selected keys, not ownership of the entire file.

## Better controls explanations

Build a proper guide with categories: Getting started, Movement, Katana & defense, Bow & arrows, Ghost weapons, Items & gestures, Calibration & recentering. Use the same Mincho headings, dark surfaces, thin gold rules, ivory instructional text, and occasional parchment practice notes. Keep the five essential actions as a compact overview; each expands into a detailed teaching panel.

Each action panel should contain:

1. A plain-language goal, e.g. Draw and sheathe your katana.
2. A source-verified controller diagram with numbered callouts and separate left/right hands.
3. Short ordered instructions stating hand, button, tap/hold/release, gesture, and timing where verified.
4. What the player should see or feel when successful.
5. Context exceptions (bow raised, menu open, item held, Ghost Stance, handedness).
6. Common mistake and recovery; physical space/comfort advice only where relevant.
7. Optional “Practice this” instruction that never sends game input from the guide.

Controls data belongs in a structured catalog: action ID, category, input profile, prerequisites, ordered steps, tap/hold threshold source, contextual overrides, expected result, illustration, and verification source. Adapt button names and diagrams to the runtime's actual interaction profile; a headset name alone is not sufficient. Retain an explicit pending state for unverified mappings, rather than copying Touch labels onto PS VR2 or Index.

Verify against current `README.md`, `mod/src/vrinput.h`, `mod/src/xrinput.h`, and current wheel/input consumers. Resolve contradictory older summaries against implementation. Explain tap X = heal, hold X = wheel, choice with right stick, and release to confirm only where that mapping remains current. Document how raising the bow changes the right stick. Separate physical gestures from button alternatives. Never copy Bloodborne controls.

## Component expansion contract

Use the existing `.page-header`, `.page-body`, `.tabs`, `.setting-row`, `.field`, `.note`, `.paper-panel`, `.control-row`, `.savebar`, and dialog styles. Extract these into framework components if appropriate; keep CSS variables authoritative. Preserve visible keyboard focus and logical reading order. Long instructions must wrap and scroll, never shrink to unreadable type. Every new page gets narrow-width, keyboard, and text-scaling checks.

An annotated controller diagram must have a text equivalent. Do not hide essential instructions in hover-only tooltips. No autoplay audio or motion. Additional diagrams should be editable vector assets, using the existing ivory/sage/gold visual language. Add dark photographic or generated art only as quiet section accents, never behind dense steps.
