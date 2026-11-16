#pragma once
#include <windows.h>
#include <cwchar>
#include <cstdlib>
namespace render_config {
struct Settings {
    int foveated = 1, frameGen = 0;
    float shadowMargin = 5.0f;
    wchar_t runtime[32] = L"auto", runtimeJson[MAX_PATH] = L"";
    void read(const wchar_t *ini) {
        foveated = GetPrivateProfileIntW(L"gotvr", L"foveated_dlss", 1, ini) != 0;
        frameGen = GetPrivateProfileIntW(L"gotvr", L"vr_frame_generation", 0, ini);
        if (frameGen < 0 || frameGen > 2) frameGen = 0;
        wchar_t n[32]; GetPrivateProfileStringW(L"gotvr", L"vr_shadow_fov_margin_deg", L"5", n, 32, ini);
        const float m = (float)_wtof(n); shadowMargin = m >= 0 && m <= 15 ? m : 5.0f;
        GetPrivateProfileStringW(L"gotvr", L"vr_runtime", L"auto", runtime, 32, ini);
        GetPrivateProfileStringW(L"gotvr", L"xr_runtime_json", L"", runtimeJson, MAX_PATH, ini);
    }
};
}
