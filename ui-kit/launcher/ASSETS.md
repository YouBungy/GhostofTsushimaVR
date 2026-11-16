# Asset provenance

- `assets/launcher-icon.svg`: original code-authored Wind Gate vector icon (2026-11-08), with ivory torii, vermilion sun, and gold wind strokes. PNG/ICO exports are generated deterministically by `assets/build-icon.cjs`. The launcher favicon now uses this original icon; the pre-existing icon below remains preserved.

- `assets/tsushima-dusk.png`: original landscape generated for this project with the built-in image generation tool on 2026-11-07. It is not an extracted game asset or a screenshot. Copied into the kit so it has no dependency on the generation cache. Keep the full original composition; CSS crops it for the hero.
- `../fonts/ShipporiMincho-Regular-sub.ttf` and `ShipporiMincho-SemiBold-sub.ttf`: existing project font subsets, supplied with `../fonts/OFL.txt`. Ship the license and check character coverage when adding languages.
- Segoe UI: system font, not redistributed by this kit. Yu Mincho / Georgia are system fallbacks.
- Controller illustration: original inline SVG in `app.js`, illustrative generic motion controllers, not a hardware-accurate binding diagram. Replace or expand with verified hardware-specific illustrations for production.
- Sidebar crest: Unicode ornament, not the official Sakai crest or official game logo. Main title is set in the bundled font, not a copied wordmark.
- `../icon/icon.svg`: pre-existing project favicon; provenance not independently re-audited in this task. Review before shipping it as a product asset.
- No music, extracted game art, Bloodborne art, or external asset CDN is used. Keep independent fan-project attribution in the production About view.

## Exact landscape prompt

Use case: stylized-concept. Create an exquisite wide 16:9 cinematic landscape background for a Ghost of Tsushima inspired fan VR launcher. No text, no lettering, no UI, no logos. Art direction: Japanese ink wash meeting rich painterly AAA game concept art, deep charcoal and desaturated jade hills, ivory pampas grass bending in the wind in the bottom foreground, mist threading layered mountainous coastline, ancient red torii on the far right ridge, a lone small cloaked samurai seen from behind near the right third beneath a wind-bent pine, distant muted vermilion setting sun in the upper right. Sparse drifting red maple leaves. Atmospheric quiet, gorgeous fine natural detail and paper grain, elegant and dramatic rather than fantasy. Composition essential: left 45 percent is predominantly dark mist and shadow with little detail so cream typography can be laid over later; all focal scenery occupies the right 55 percent. Dark bottom edge for UI integration. Landscape must fill frame edge to edge. Original composition, not a game screenshot.
