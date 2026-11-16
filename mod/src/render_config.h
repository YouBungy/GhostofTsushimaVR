#pragma once
#include <windows.h>
#include <cwchar>
#include <cstdlib>
namespace render_config {
struct Settings {
    int foveated = 1, frameGen = 0;
    // OFXR's own settings code forces its backend to 0 whenever DLSS frame generation is selected (its V609 contract:
    // another backend also selects another presenter). A provider's request goes past that code, so the host asks for it.
    // -1 leaves OFXR's backend as its profile has it (the behaviour before 0.18.100).
    int ofxrBackend = 0;
    float shadowMargin = 5.0f;
    wchar_t runtime[32] = L"auto", runtimeJson[MAX_PATH] = L"";
    void read(const wchar_t *ini) {
        foveated = GetPrivateProfileIntW(L"gotvr", L"foveated_dlss", 1, ini) != 0;
        frameGen = GetPrivateProfileIntW(L"gotvr", L"vr_frame_generation", 0, ini);
        if (frameGen < 0 || frameGen > 2) frameGen = 0;
        ofxrBackend = (int)GetPrivateProfileIntW(L"gotvr", L"ofxr_dlssg_backend", 0, ini);
        if (ofxrBackend < -1 || ofxrBackend > 3) ofxrBackend = 0;
        wchar_t n[32]; GetPrivateProfileStringW(L"gotvr", L"vr_shadow_fov_margin_deg", L"5", n, 32, ini);
        const float m = (float)_wtof(n); shadowMargin = m >= 0 && m <= 15 ? m : 5.0f;
        GetPrivateProfileStringW(L"gotvr", L"vr_runtime", L"auto", runtime, 32, ini);
        GetPrivateProfileStringW(L"gotvr", L"xr_runtime_json", L"", runtimeJson, MAX_PATH, ini);
    }
};
}
