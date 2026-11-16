# Applying the GoT theme to the bldbrne-vr launcher

Files in `source/launcher/` of bldbrne-vr (line numbers from the HEAD I read). Add `got_theme.h` beside `main.cpp`.

1. **Include.** After the `gold`/`muted` declaration (line 125): `#include "got_theme.h"`.
2. **Theme.** Replace the body of `Theme()` (lines 247-276) with `got::ApplyTheme(scale, gold, muted);`.
3. **Fonts** (lines 2205-2210). Keep `add_font(L"segoeui.ttf", 16);` as the body face, then:
   ```cpp
   const auto exeDir = /* directory of the running exe */;
   heading_font = got::LoadMincho(io, exeDir, fonts, S(32));
   brand_font   = got::LoadMincho(io, exeDir, fonts, S(20));
   ```
   The first font added is ImGui's default, so Segoe stays the body.
4. **Play button** (lines 853-855): replace the three `PushStyleColor` lines with `got::PushPlayButton();`. The label strings become `"ENTER"` / `"IN TSUSHIMA"` / `"COMPLETE SETUP TO PLAY"` (or your own words).
5. **Update button** (lines 782-785 and 1896-1899): replace the four pushes with `got::PushUpdateButton();`. Pop counts stay 4 (update) and 3 (play).
6. **Title rule.** In `Title()` after `ImGui::PopFont();` add `got::Rule(ImGui::GetContentRegionAvail().x);`.
7. **Sidebar** (line 1946 onward): sidebar child background `{0.035f, 0.038f, 0.04f, 1}` becomes `got::side`. After each sidebar `Selectable`, call `got::SidebarMark(page == i);`.
8. **Brand string.** Line 1949 `"Bldbrne-VR"` becomes your name. Eyebrows are already letter-spaced strings, e.g. `"T H E   G A T E"`.
9. **Icon.** Replace `assets/app-icon.ico` (the .rc and CMake already point there) and `assets/icon.png` (README).
10. **Kurosawa toggle (optional).** Add a checkbox on the VR settings page that sets `got::kurosawa` then calls `got::ApplyTheme(scale, gold, muted)`.

Not touched: layout, update flow, settings pages. The skin is colors, fonts, rounding and two small draw-list marks.
