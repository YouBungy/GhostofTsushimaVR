#pragma once
#include <windows.h>
#include <cwchar>
#include <string>

namespace startup_graphics {
struct Choice {
    int aa = -1, method = -1, quality = -1;
    const char *name = "game";
};

// vr_aa -> the upscaler asked for: 0 none (the game's TAA), 1 DLSS, 2 FSR
enum { kNone = 0, kDlss = 1, kFsr = 2 };
inline int upscalerOf(const wchar_t *aa) { return aa && !_wcsicmp(aa, L"dlss") ? kDlss : aa && !_wcsicmp(aa, L"fsr") ? kFsr : kNone; }
// the INI key that holds the upscaler's quality
inline const wchar_t *qualityKey(int upscaler) { return upscaler == kFsr ? L"fsr_quality" : L"dlss_quality"; }
// ... and its value when the key is not there: DLSS leaves the choice to the game's menu (as it always did), FSR starts at Quality - vr_aa = fsr
// alone must switch FSR on
inline const wchar_t *qualityDefault(int upscaler) { return upscaler == kFsr ? L"quality" : L"game"; }

// The game's settings (its settings table, read by 0x4695F0): UpscaleMethod None 0 / DLSS 1 / FSR 2 / XeSS 3; UpscaleQuality Ultra Performance 0 /
// Performance 1 / Balanced 2 / Quality 3; AA ... TAA 3 / DLAA 4 / FSR native 5 / XeAA 6 - the AA modes 4 - 6 pick their upscaler at native size, and
// only while the method is None.
inline Choice chooseFor(int upscaler, const wchar_t *quality) {
    if (upscaler == kNone) return {-1, 0, -1, "taa (no upscaler)"};
    if (upscaler == kFsr) {
        const struct { const wchar_t *setting; Choice choice; } fsr[] = {
            {L"ultra_performance", {-1, 2, 0, "fsr ultra_performance"}},
            {L"performance", {-1, 2, 1, "fsr performance"}},
            {L"balanced", {-1, 2, 2, "fsr balanced"}},
            {L"quality", {-1, 2, 3, "fsr quality"}},
            {L"native", {5, 0, -1, "fsr native"}},
        };
        for (const auto &option : fsr) {
            if (quality && !_wcsicmp(quality, option.setting)) return option.choice;
        }
        return {};
    }
    const struct { const wchar_t *setting; Choice choice; } choices[] = {
        {L"ultra_performance", {-1, 1, 0, "ultra_performance"}},
        {L"performance", {-1, 1, 1, "performance"}},
        {L"balanced", {-1, 1, 2, "balanced"}},
        {L"quality", {-1, 1, 3, "quality"}},
        {L"dlaa", {4, 0, -1, "dlaa"}},
    };
    for (const auto &option : choices) {
        if (quality && !_wcsicmp(quality, option.setting)) return option.choice;
    }
    return {};
}
inline Choice choose(bool dlss, const wchar_t *quality) { return chooseFor(dlss ? kDlss : kNone, quality); }

// Clear saved DLAA on an explicit switch to TAA or an upscaling preset.
// The retail NGX creation path reads AA 4 and overrides the upscaling preset.
// A saved FSR native / XeAA mode (5 / 6) runs that upscaler while the method is None: cleared on a switch to TAA as well.
constexpr int antiAliasingForSaved(int method, int configuredAa, DWORD savedAa) {
    return configuredAa < 0 && (((method == 0 || method == 1) && savedAa == 4) || (method == 0 && (savedAa == 5 || savedAa == 6))) ? 3 : configuredAa;
}

constexpr bool matchesStartupChoice(Choice desired, int aa, int method, int quality) {
    const int wantedAa = antiAliasingForSaved(desired.method, desired.aa, (DWORD)aa);
    return desired.method == method && (desired.quality < 0 || desired.quality == quality)
        && (wantedAa < 0 || wantedAa == aa);
}

inline constexpr wchar_t kGraphicsKey[] =
    L"Software\\Sucker Punch Productions\\Ghost of Tsushima DIRECTOR'S CUT\\Graphics";

// An existing Graphics key owns the profile even if a field is missing.
inline LSTATUS openProfile(std::wstring &path, REGSAM access, HKEY &key) {
    LSTATUS status = RegOpenKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, access, &key);
    if (status == ERROR_FILE_NOT_FOUND) {
        const auto separator = path.find_last_of(L'\\');
        if (separator == std::wstring::npos) return status;
        path.erase(separator);
        status = RegOpenKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, access, &key);
    }
    return status;
}
}
