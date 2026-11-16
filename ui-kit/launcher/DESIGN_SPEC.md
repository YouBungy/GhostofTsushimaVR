# Winds of Tsushima — design specification

**Owner update:** `OWNER_REQUIREMENTS.md` governs defaults and production presentation. Preserve owner INI values and use them as defaults; no concept/demo labels, fabricated status, or simulated successes in the interface. `EXTENDING_THE_THEME.md` defines reusable expansion patterns for settings and detailed control tutorials. Earlier descriptions of simulated update states below are design history only, not a shipping or current-reference requirement.

## Intent

The launcher should feel like pausing at the edge of Tsushima before entering it. Build a cinematic composition with a readable tool layer. The landscape supplies richness; the controls supply clarity. Avoid a generic dashboard, a wall of rounded cards, a copied game menu, or decorative Japanese characters with no meaning.

The main composition is a vertical dark navigation rail, a full-width landscape, an oversized serif title on its shadowed left side, a single vermilion play action, and six quiet setup fields underneath. The right side of the landscape remains unobstructed. The setting sun, lone traveler, torii, coastline, and wind-bent pine form the visual focus. Do not cover these with status cards.

## Typography and materials

- Shippori Mincho Regular for titles and expressive copy; SemiBold for small brand text. Use existing OFL-licensed subsets and ship the license. Verify additional glyph coverage before localization.
- Segoe UI for controls, instructions, status, and paragraphs. Never use the decorative face for dense configuration explanations.
- Use `tokens.json` / `theme.css` values. Warm ivory is primary text. Muted sage is secondary text. Gold marks selection, focus, and section labels. Vermilion belongs to the primary action. Parchment appears once on the Controls page as a teaching note.
- Surfaces are charcoal with a slight forest tint. Thin rules and generous gaps separate content. Corners are nearly square (3 px). Avoid glow, glass cards, gradients behind every control, or bright saturated green success banners.
- The generated landscape already contains paper texture. Do not add noise over text or controls.

## Layout

Design baseline: 1366 × 900 logical pixels; comfortable range 1100–1600 px wide. Sidebar 216 px; top bar 62 px; main inset 38 px. Hero 410 px tall, 470 on very wide layouts. Three-column, two-row essentials grid. Pages scroll; never shrink labels to force an arbitrary height. At 900 px height, the Play essentials and collapsed companions should be easy to reach.

At widths below 1050 px reduce inset to 25 px and sidebar to 185 px. Below 760 px navigation becomes horizontal; essentials become two columns; stacked settings rows and single-column cards replace split layouts. At 200% zoom the document must remain navigable without clipped controls. Production desktop chrome should use real minimize/close controls; the preview intentionally does not fake them.

## Page content

**Play:** Hero and action; Flat/VR; render method; OpenXR runtime; headset/control guide; per-eye output size; DLSS quality. Companions start collapsed. Game/runtime/headset status is a slim strip with details behind one action. Show an actionable setup failure in this region, not a permanent wall of warnings. Label runtime unknown as unknown; do not imply connected hardware from a preference.

**Settings:** Four initial categories (Picture, Comfort, HUD & audio, System), search across all categories, clear explanations, and a sticky dirty-state bar. Search key names as well as labels. Advanced diagnostics and calibration values are not ordinary player settings. In production, raw key names can sit behind “Show INI names.” Save patches only changed keys. Review displays an exact before/after diff, unlike the prototype’s illustrative managed-key summary.

**Controls:** A visual controller reference plus five essential actions. Touch mappings are documented; Index, PS VR2, and other profiles require verified translations. Pending mappings must not display invented bindings. Add progressive detail for katana, blocking, bows, throwables, and calibration when checked against current source. Selection never changes saved grips or hardware identity.

**Updates:** Version and channel, release notes, separate companion packages, backup/restore. Keep a playable installed release usable when update checks fail. Simulated lifecycle in prototype: idle → checking → available → downloading → ready → review → complete, plus offline/retry. Production also needs incompatible, integrity failure, insufficient space, game running, cancellation, rollback, and restoration failure.

## Component states

| Component | Required states |
|---|---|
| Play action | Ready / dirty “Save & play” / setup blocked / launching / running / failed |
| Setting | Default / hover / focus / changed / disabled with reason / invalid |
| Save bar | Clean / dirty / validating / writing / failed / saved |
| Companion | Missing / detected / incompatible / downloading / verifying / installing / installed / failed |
| Runtime | System default / discovered / custom valid / custom missing / unavailable |
| Headset | Not scanned / disconnected / detected name and profile / unsupported profile |
| Update | Idle / offline / available / downloading / staged / applying / restored / failed |

Keep the primary action verb literal. “Enter Tsushima” is appropriate only when launch is available; failures should say “Locate game” or “Choose runtime,” with the fix nearby. No fake progress estimates or fabricated device/version data.

## Motion and accessibility

Hover/focus transitions 180 ms. No autoplay sound, background parallax, animated grass, or perpetual particle field by default. Honor reduced motion. If atmosphere is animated later, make it optional and stop it while the window is hidden.

Use native labeled controls, visible keyboard focus, semantic navigation, a main-content skip link, accessible modal dialogs with Escape dismissal and focus return, and live status text. Selection uses a border/shape as well as color. Body text must reach 4.5:1 contrast; large text and non-text controls 3:1. Use at least 44 px targets for primary controls; desktop secondary actions may be more compact where space is limited. Review at 100%, 150%, and 200% scaling.

Ink cinema is a launcher appearance preference only. Persist it in launcher-owned settings; never write a game color/graphics option from this toggle.
