#pragma once
#include <windows.h>
#include <cwchar>
#include <cstdlib>
#include "render_policy.h"
namespace render_config {
struct Settings {
    int foveated = 1, frameGen = 0;
    // 26 Nov foveated_dlss_border (-1): Cheeky's red alignment border, sent with GoTVR's own request so it cannot be lost - Cheeky saves its whole
    // CheekyFoveatedDLSS.ini from memory when a request is applied, so an edit made to that file while a session runs is written over (Liam, 16:11).
    // -1 = Cheeky's own setting is left as it is; 1 = on; 0 = off.
    int border = -1;
    bool autoCenterMotion=true;
    bool guided() const { return render_policy::guidedFrameGen(frameGen); }
    // OFXR's own settings code forces its backend to 0 whenever DLSS frame generation is selected (its V609 contract:
    // another backend also selects another presenter). A provider's request goes past that code, so the host asks for it.
    // -1 leaves OFXR's backend as its profile has it (the behaviour before 0.18.100).
    int ofxrBackend = 0;
    // Optical frame generation (vr_frame_generation 1). OFXR makes two generated frames per real one (3x) only on its NVIDIA optical-flow
    // "djules" route (backend 3: its own settings page offers the 2X / 3X choice for optical flow on that backend alone); on FidelityFX
    // (backend 0) a 3x choice silently runs 2x. The host therefore asks for the backend that fits the multiplier OFXR's profile holds
    // (triple_frame_gen, the launcher's "OFXR multiplier"): ofxr_optical_backend (0) at 2x, ofxr_optical_3x_backend (3) at 3x. -1 = leave.
    int ofxrOpticalBackend = 0, ofxrOptical3xBackend = 3; bool ofxrTriple = false;
    float shadowMargin = 5.0f;
    wchar_t runtime[32] = L"auto", runtimeJson[MAX_PATH] = L"";
    void read(const wchar_t *ini) {
        foveated = GetPrivateProfileIntW(L"gotvr", L"foveated_dlss", 1, ini) != 0;
        autoCenterMotion = GetPrivateProfileIntW(L"gotvr", L"foveated_dlss_auto_motion", 1, ini)!=0;
        border = (int)GetPrivateProfileIntW(L"gotvr", L"foveated_dlss_border", -1, ini); if (border < -1 || border > 1) border = -1;
        frameGen = GetPrivateProfileIntW(L"gotvr", L"vr_frame_generation", 0, ini);
        if (frameGen < 0 || frameGen > 3) frameGen = 0;
        ofxrBackend = (int)GetPrivateProfileIntW(L"gotvr", L"ofxr_dlssg_backend", 0, ini);
        if (ofxrBackend < -1 || ofxrBackend > 3) ofxrBackend = 0;
        ofxrOpticalBackend = (int)GetPrivateProfileIntW(L"gotvr", L"ofxr_optical_backend", 0, ini);
        if (ofxrOpticalBackend < -1 || ofxrOpticalBackend > 3) ofxrOpticalBackend = 0;
        ofxrOptical3xBackend = (int)GetPrivateProfileIntW(L"gotvr", L"ofxr_optical_3x_backend", 3, ini);
        if (ofxrOptical3xBackend < -1 || ofxrOptical3xBackend > 3) ofxrOptical3xBackend = 3;
        wchar_t n[32]; GetPrivateProfileStringW(L"gotvr", L"vr_shadow_fov_margin_deg", L"5", n, 32, ini);
        const float m = (float)_wtof(n); shadowMargin = m >= 0 && m <= 15 ? m : 5.0f;
        GetPrivateProfileStringW(L"gotvr", L"vr_runtime", L"auto", runtime, 32, ini);
        GetPrivateProfileStringW(L"gotvr", L"xr_runtime_json", L"", runtimeJson, MAX_PATH, ini);
    }
};
}
