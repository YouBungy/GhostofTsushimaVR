// GoTVR launcher theme for the bldbrne-vr launcher (Dear ImGui, source/launcher/main.cpp).
// Ink-wash palette: sumi black surfaces, bone-paper text, crimson for the one action, gold leaf for labels.
// Paste near the top of main.cpp (after `gold`/`muted` are declared) and follow the numbered patch list in GOT_THEME_PATCH.md.
#pragma once

namespace got {
// --- palette (sRGB, 0..1) ---------------------------------------------------------------------------------
static const ImVec4 ink      {0.051f, 0.055f, 0.059f, 1};   // #0D0E0F window
static const ImVec4 charcoal {0.090f, 0.094f, 0.102f, 1};   // #17181A panels
static const ImVec4 well     {0.063f, 0.067f, 0.071f, 1};   // #101112 inputs
static const ImVec4 side     {0.039f, 0.039f, 0.043f, 1};   // #0A0A0B sidebar
static const ImVec4 line     {0.184f, 0.176f, 0.161f, 1};   // #2F2D29
static const ImVec4 bone     {0.910f, 0.878f, 0.800f, 1};   // #E8E0CC text
static const ImVec4 ash      {0.604f, 0.580f, 0.525f, 1};   // #9A9486 hints
static const ImVec4 crimson  {0.647f, 0.153f, 0.122f, 1};   // #A5271F
static const ImVec4 crimsonHi{0.761f, 0.231f, 0.180f, 1};   // #C23B2E
static const ImVec4 leaf     {0.788f, 0.635f, 0.353f, 1};   // #C9A25A

// Kurosawa: the game's black-and-white mode. Crimson and gold fall back to greys; nothing else changes.
static bool kurosawa = false;
static ImVec4 Red()   { return kurosawa ? ImVec4{0.40f, 0.40f, 0.40f, 1} : crimson; }
static ImVec4 RedHi() { return kurosawa ? ImVec4{0.55f, 0.55f, 0.55f, 1} : crimsonHi; }
static ImVec4 Label() { return kurosawa ? ash : leaf; }
static ImVec4 Mix(ImVec4 a, ImVec4 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, 1}; }

// Replaces Theme(). Same call site; `scale` and `muted`/`gold` are the launcher's own globals.
static void ApplyTheme(float scale, ImVec4 &gold, ImVec4 &muted) {
    ImGui::StyleColorsDark();
    auto &s = ImGui::GetStyle();
    s.WindowPadding = {0, 0};
    s.FramePadding = {12, 9};
    s.ButtonTextAlign = {0.5f, 0.5f};
    s.SelectableTextAlign = {0.0f, 0.5f};
    s.ItemSpacing = {10, 12};
    s.FrameRounding = s.ChildRounding = s.PopupRounding = 2;   // ink and paper are square-cut; bldbrne uses 3
    s.GrabRounding = 2;
    s.ScrollbarSize = 10;
    s.FrameBorderSize = 1;
    gold = Label();           // every existing TextColored(gold, ...) becomes gold leaf
    muted = ash;
    auto *c = s.Colors;
    c[ImGuiCol_WindowBg] = c[ImGuiCol_ChildBg] = charcoal;
    c[ImGuiCol_PopupBg] = {0.075f, 0.078f, 0.082f, 1};
    c[ImGuiCol_Text] = bone;
    c[ImGuiCol_TextDisabled] = ash;
    c[ImGuiCol_Border] = c[ImGuiCol_Separator] = line;
    c[ImGuiCol_FrameBg] = well;
    c[ImGuiCol_FrameBgHovered] = Mix(well, Label(), 0.14f);
    c[ImGuiCol_FrameBgActive] = Mix(well, Label(), 0.22f);
    c[ImGuiCol_Button] = {0.133f, 0.129f, 0.125f, 1};
    c[ImGuiCol_ButtonHovered] = Mix(charcoal, Label(), 0.30f);
    c[ImGuiCol_ButtonActive] = Mix(charcoal, Label(), 0.40f);
    c[ImGuiCol_Header] = Mix(charcoal, Red(), 0.22f);                 // selected sidebar row: a wash of red
    c[ImGuiCol_HeaderHovered] = Mix(charcoal, Red(), 0.38f);
    c[ImGuiCol_HeaderActive] = Mix(charcoal, Red(), 0.50f);
    c[ImGuiCol_CheckMark] = c[ImGuiCol_SliderGrab] = Label();
    c[ImGuiCol_SliderGrabActive] = bone;
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = Mix(charcoal, Red(), 0.25f);
    c[ImGuiCol_ScrollbarGrab] = line;
    c[ImGuiCol_ScrollbarGrabHovered] = ash;
    c[ImGuiCol_ModalWindowDimBg] = {0, 0, 0, 0.62f};
    s.ScaleAllSizes(scale);
}

// The Play button: crimson sun. Replaces the three PushStyleColor lines in PlayButton().
static void PushPlayButton() {
    ImGui::PushStyleColor(ImGuiCol_Button, Red());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, RedHi());
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, Mix(Red(), ImVec4{0, 0, 0, 1}, 0.25f));
}
// The "update now" button stays gold so it never competes with Play.
static void PushUpdateButton() {
    ImGui::PushStyleColor(ImGuiCol_Button, Label());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Mix(Label(), bone, 0.25f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, Mix(Label(), ImVec4{0, 0, 0, 1}, 0.2f));
    ImGui::PushStyleColor(ImGuiCol_Text, ink);
}

// A brush-red hairline that fades to the border colour. Call after the title in Title().
static void Rule(float width) {
    auto *dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImU32 a = ImGui::GetColorU32(Red()), b = ImGui::GetColorU32(ImVec4{line.x, line.y, line.z, 0.0f});
    dl->AddRectFilledMultiColor({p.x, p.y}, {p.x + width * 0.30f, p.y + 2}, a, a, a, a);
    dl->AddRectFilledMultiColor({p.x + width * 0.30f, p.y}, {p.x + width, p.y + 2}, a, b, b, a);
    ImGui::Dummy({0, 6});
}

// Sidebar: a 2px crimson edge on the selected row. Call right after the Selectable() for page i, passing its selected state.
static void SidebarMark(bool selected) {
    if (!selected) return;
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImGui::GetWindowDrawList()->AddRectFilled({a.x, a.y}, {a.x + 2, b.y}, ImGui::GetColorU32(RedHi()));
}

// Fonts. Windows ships Segoe UI, so the body stays system-side; the mincho face is one 235 KB subset (Latin, kana, 対馬)
// shipped beside the exe in fonts\. Falls back to Yu Mincho, then Georgia, which every Windows install has.
static ImFont *LoadMincho(ImGuiIO &io, const std::filesystem::path &exeDir, const std::filesystem::path &winFonts, float px) {
    namespace fs = std::filesystem;
    for (const fs::path &f : {exeDir / "fonts" / "ShipporiMincho-SemiBold-sub.ttf", winFonts / "yumin.ttf", winFonts / "georgia.ttf"}) {
        if (!fs::exists(f)) continue;
        // kana + the two kanji: ImGui builds only the ranges asked for
        static const ImWchar ranges[] = {0x0020, 0x00FF, 0x2013, 0x2026, 0x3040, 0x30FF, 0x5BFE, 0x5BFE, 0x99AC, 0x99AC, 0};
        if (ImFont *r = io.Fonts->AddFontFromFileTTF(f.string().c_str(), px, nullptr, ranges)) return r;
    }
    return io.Fonts->AddFontDefault();
}
} // namespace got
