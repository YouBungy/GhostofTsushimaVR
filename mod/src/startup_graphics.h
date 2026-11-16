#pragma once
#include <windows.h>
#include <cwchar>
#include <string>

namespace startup_graphics {
struct Choice {
    int aa = -1, method = -1, quality = -1;
    const char *name = "game";
};

inline Choice choose(bool dlss, const wchar_t *quality) {
    if (!dlss) return {-1, 0, -1, "taa (no upscaler)"};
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

// Clear saved DLAA on an explicit switch to TAA or an upscaling preset.
// The retail NGX creation path reads AA 4 and overrides the upscaling preset.
constexpr int antiAliasingForSaved(int method, int configuredAa, DWORD savedAa) {
    return (method == 0 || method == 1) && configuredAa < 0 && savedAa == 4 ? 3 : configuredAa;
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
