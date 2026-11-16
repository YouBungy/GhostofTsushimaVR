#pragma once
#include "render_config.h"
#include "render_policy.h"
#include "third_party/ofxr/provider_api.hpp"
namespace render_bridge {
static render_config::Settings cfg;
static const char *layerName = "XR_APILAYER_OFXRBridge";
static bool requested = false, active = false;
static decltype(&OFXR_GetControlSnapshotV2) getControl;
static decltype(&OFXR_RequestControlV2) setControl;
static decltype(&OFXR_PublishDlssGuidesV2) publish;
static decltype(&OFXR_RetireDlssGuideStreamV2) retire;
static decltype(&OFXR_GetDlssGuideStatisticsV2) statistics;
static uint32_t previousFrame[2] = {};
static uint64_t accepted = 0, rejected = 0, gapResets = 0;
static bool file(const wchar_t *path) { const DWORD a = GetFileAttributesW(path); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static bool runtime(const wchar_t *dir) {
    wchar_t ini[MAX_PATH], value[MAX_PATH] = {}; swprintf(ini, MAX_PATH, L"%ls\\gotvr.ini", dir); cfg.read(ini);
    {   // the multiplier OFXR itself will run: its per-app profile for this host, else its profile folder's own file (the launcher writes both)
        wchar_t p[MAX_PATH]; int t = -1; swprintf(p, MAX_PATH, L"%ls\\OFXR\\profiles\\Profiles\\GoTVRHost.exe.ini", dir); if (file(p)) t = (int)GetPrivateProfileIntW(L"ofxr", L"triple_frame_gen", -1, p);
        if (t < 0) { swprintf(p, MAX_PATH, L"%ls\\OFXR\\profiles\\ofxr-bridge.ini", dir); if (file(p)) t = (int)GetPrivateProfileIntW(L"ofxr", L"triple_frame_gen", -1, p); }
        cfg.ofxrTriple = t > 0;
        if (cfg.frameGen == 1) logf("OFXR optical frame generation: OFXR's profile asks for %s -> backend %d is requested (%s; ofxr_optical_backend %d, ofxr_optical_3x_backend %d)", cfg.ofxrTriple ? "3x (two generated frames per real one)" : t == 0 ? "2x" : "2x (no triple_frame_gen found)",
            cfg.ofxrTriple ? cfg.ofxrOptical3xBackend : cfg.ofxrOpticalBackend, (cfg.ofxrTriple ? cfg.ofxrOptical3xBackend : cfg.ofxrOpticalBackend) == 3 ? "NVIDIA optical flow, the route that can do 3x" : (cfg.ofxrTriple ? cfg.ofxrOptical3xBackend : cfg.ofxrOpticalBackend) == 0 ? "FidelityFX optical flow: 2x only" : (cfg.ofxrTriple ? cfg.ofxrOptical3xBackend : cfg.ofxrOpticalBackend) < 0 ? "left as OFXR has it" : "NVIDIA optical flow", cfg.ofxrOpticalBackend, cfg.ofxrOptical3xBackend); }
    wchar_t selection[32]; GetPrivateProfileStringW(L"gotvr", L"vr_runtime", L"", selection, 32, ini);
    // Preserve the older explicit-manifest option only when the new selector is absent.
    if ((!selection[0] && cfg.runtimeJson[0]) || !_wcsicmp(cfg.runtime, L"custom")) {
        if (!cfg.runtimeJson[0]) { logf("runtime: custom requires xr_runtime_json"); return false; }
        if (cfg.runtimeJson[1] == L':' || cfg.runtimeJson[0] == L'\\') wcsncpy(value, cfg.runtimeJson, MAX_PATH - 1);
        else swprintf(value, MAX_PATH, L"%ls\\%ls", dir, cfg.runtimeJson);
    } else if (!_wcsicmp(cfg.runtime, L"auto")) {
        logf("runtime: automatic (OpenXR loader selection)"); return true;
    } else if (!_wcsicmp(cfg.runtime, L"steamvr")) {
        wchar_t steam[MAX_PATH] = {}; DWORD bytes = sizeof steam;
        if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, steam, &bytes) != ERROR_SUCCESS) return false;
        swprintf(value, MAX_PATH, L"%ls\\steamapps\\common\\SteamVR\\steamxr_win64.json", steam);
    } else if (!_wcsicmp(cfg.runtime, L"virtualdesktop") || !_wcsicmp(cfg.runtime, L"oculus")) {
        wchar_t pf[MAX_PATH] = {}; GetEnvironmentVariableW(L"ProgramFiles", pf, MAX_PATH);
        swprintf(value, MAX_PATH, !_wcsicmp(cfg.runtime, L"oculus") ? L"%ls\\Oculus\\Support\\oculus-runtime\\oculus_openxr_64.json" : L"%ls\\Virtual Desktop Streamer\\OpenXR\\virtualdesktop-openxr.json", pf);
    } else { logf("runtime: unknown vr_runtime=%ls", cfg.runtime); return false; }
    if (!file(value)) { logf("runtime: selected manifest missing: %ls; use custom for another install location", value); return false; }
    if (!SetEnvironmentVariableW(L"XR_RUNTIME_JSON", value)) return false;
    logf("runtime: process-local selection %ls", value); return true;
}
static bool setup(const wchar_t *dir) {
    wchar_t path[MAX_PATH]; swprintf(path, MAX_PATH, L"%ls\\OFXR\\XR_APILAYER_OFXRBridge.json", dir);
    requested = cfg.frameGen != 0;
    if (!requested) { SetEnvironmentVariableW(L"XRFG_DISABLE_OFXR_BRIDGE", L"1"); return true; }
    if (!file(path)) { logf("OFXR: local manifest missing; FG unavailable"); requested = false; SetEnvironmentVariableW(L"XRFG_DISABLE_OFXR_BRIDGE", L"1"); return true; }
    wchar_t previous[8192] = {}, layers[8192]; GetEnvironmentVariableW(L"XR_API_LAYER_PATH", previous, 8192);
    swprintf(layers, 8192, L"%ls\\OFXR%ls%ls", dir, previous[0] ? L";" : L"", previous);
    SetEnvironmentVariableW(L"XR_API_LAYER_PATH", layers);
    // Suppress the globally registered implicit copy. Our explicit manifest is
    // still enabled by name; its private profile has no launcher arm event.
    SetEnvironmentVariableW(L"XRFG_DISABLE_OFXR_BRIDGE", L"1");
    swprintf(path, MAX_PATH, L"%ls\\OFXR\\profiles", dir); CreateDirectoryW(path, nullptr);
    SetEnvironmentVariableW(L"OFXR_BRIDGE_PROFILE_DIR", path);
    {   // 0.22.256 (owner, 16 Nov: "Turn it on but ONLY for 3x optical fg because the other settings seemed to work fine"): OFXR v773 at 3x on its Virtual
        // Desktop path makes no generated frame once its frame generation was switched off once (a menu, a load: its presenter's stop request stays latched and
        // every 3x pair is refused "synthesis busy" - his logs of 13:36 and 13:49, openxr_layer.cpp 12297 - 12311). OFXR's other transport ("SteamVR path",
        // [tray] pacing = force_steamvr in its profile folder's ofxr-bridge.ini, read at session creation) has no such refusal - the same build ran 3x on it on
        // the simulator through the same off / on switches. So: optical frame generation AND 3x -> force_steamvr for this session; anything else -> the value is
        // put back to auto, but only where this host had set it (its own marker). ofxr_3x_steamvr_path 0 in gotvr.ini = never touch it
        wchar_t gi[MAX_PATH], oi[MAX_PATH], cur[32] = {}; swprintf(gi, MAX_PATH, L"%ls\\gotvr.ini", dir); swprintf(oi, MAX_PATH, L"%ls\\ofxr-bridge.ini", path);
        const bool on = GetPrivateProfileIntW(L"gotvr", L"ofxr_3x_steamvr_path", 1, gi) != 0, want = on && cfg.frameGen == 1 && cfg.ofxrTriple;
        const bool mine = GetPrivateProfileIntW(L"gotvr_host", L"pacing_set", 0, oi) != 0; GetPrivateProfileStringW(L"tray", L"pacing", L"auto", cur, 32, oi);
        if (want && _wcsicmp(cur, L"force_steamvr")) { const BOOL ok = WritePrivateProfileStringW(L"tray", L"pacing", L"force_steamvr", oi) && WritePrivateProfileStringW(L"gotvr_host", L"pacing_set", L"1", oi);
            logf("OFXR 3x: its SteamVR transport is asked for this session ([tray] pacing %ls -> force_steamvr in OFXR's profile folder: %s) - OFXR's Virtual Desktop path makes no 3x frames after its first switch-off (ofxr_3x_steamvr_path 1)", cur, ok ? "written" : "COULD NOT write"); }
        else if (want) logf("OFXR 3x: its SteamVR transport is asked for this session ([tray] pacing is force_steamvr already; ofxr_3x_steamvr_path 1)");
        else if (mine && !_wcsicmp(cur, L"force_steamvr")) { WritePrivateProfileStringW(L"tray", L"pacing", L"auto", oi); WritePrivateProfileStringW(L"gotvr_host", L"pacing_set", L"0", oi);
            logf("OFXR: [tray] pacing put back to auto (this session is not optical 3x; the host had set force_steamvr)"); } }
    return true;
}
static void bind() {
    if (!requested) return;
    HMODULE module = GetModuleHandleW(L"XR_APILAYER_XRFrameBridge_diagnostic.dll");
    if (!module) { logf("OFXR: layer not loaded"); return; }
    const auto version = (uint32_t (*)())GetProcAddress(module, "OFXR_GetProviderApiVersionV2");
    getControl = (decltype(getControl))GetProcAddress(module, "OFXR_GetControlSnapshotV2");
    setControl = (decltype(setControl))GetProcAddress(module, "OFXR_RequestControlV2");
    publish = (decltype(publish))GetProcAddress(module, "OFXR_PublishDlssGuidesV2");
    retire = (decltype(retire))GetProcAddress(module, "OFXR_RetireDlssGuideStreamV2");
    statistics = (decltype(statistics))GetProcAddress(module, "OFXR_GetDlssGuideStatisticsV2");
    auto configure = (decltype(&OFXR_ConfigureDlssGuidesV2))GetProcAddress(module, "OFXR_ConfigureDlssGuidesV2");
    if (!version || version() != 2 || !getControl || !setControl || !publish || !retire || !configure) {
        getControl = nullptr; publish = nullptr; logf("OFXR: incompatible provider API; FG unavailable"); return;
    }
    configure(cfg.frameGen == 2 ? 1 : 0);
    logf("OFXR: provider API v2 bound; waiting for native stereo frames (mode %d)", cfg.frameGen);
}
static void control(bool native, bool afw, bool flat, bool fresh) {
    const bool allow = render_policy::nativeFg(requested, native, afw, flat, fresh);
    if (!getControl || !setControl) { active = false; return; }
    OFXR_ControlSnapshotV2 state{}; if (!getControl(&state)) { active = false; return; }
    auto want = state.desired; want.enabled = allow ? 1 : 0;
    want.frame_generation = cfg.frameGen == 2 ? 2 : 0;
    want.motion_vectors = cfg.frameGen == 2 ? 1 : 0;
    if (cfg.frameGen == 2 && cfg.ofxrBackend >= 0) want.backend = cfg.ofxrBackend;
    if (cfg.frameGen == 1) { const int b = cfg.ofxrTriple ? cfg.ofxrOptical3xBackend : cfg.ofxrOpticalBackend; if (b >= 0) want.backend = b; }   // optical: the backend that fits the multiplier (3x needs OFXR's backend 3)
    if (want.enabled != state.desired.enabled || want.frame_generation != state.desired.frame_generation || want.motion_vectors != state.desired.motion_vectors || want.backend != state.desired.backend) {
        static int told = 0;
        if (told < 8) { ++told; logf("OFXR request: enabled %d->%d, generator %d->%d, guides %d->%d, backend %d->%d (preset %d scale %d; OFXR revision %llu, sessions %u, providers %u)",
            state.desired.enabled, want.enabled, state.desired.frame_generation, want.frame_generation, state.desired.motion_vectors, want.motion_vectors,
            state.desired.backend, want.backend, want.preset, want.scale, (unsigned long long)state.revision, state.sessions, state.providers); }
        if (!setControl(&want)) { active = false; logf("OFXR: mode request refused"); return; }
    }
    if (active != allow) { previousFrame[0] = previousFrame[1] = 0;
        logf("OFXR: frame generation %s (native %d AFW %d flat %d fresh %d)", allow ? "allowed" : "disabled", native, afw, flat, fresh); }
    active = allow;
    static uint64_t lastStats = 0; const uint64_t now = GetTickCount64();
    if (active && statistics && now - lastStats > 10000) {
        lastStats = now; OFXR_DlssGuideStatisticsV2 s{};
        if (statistics(&s)) { static uint64_t usedBefore = 0, publishedBefore = 0;
            // 'used' rises only when OFXR's generator made a frame pair from a guide pair: none in 10 s = no generated frames.
            const uint64_t du = s.used >= usedBefore ? s.used - usedBefore : s.used, dp = s.published >= publishedBefore ? s.published - publishedBefore : s.published;
            usedBefore = s.used; publishedBefore = s.published;
            logf("OFXR guide status: published %llu matched %llu used %llu stale %llu failures %llu status %u; ready %u errors %u last %d | last 10 s: published %llu, used %llu%s; backend %d generator %d",
            (unsigned long long)s.published, (unsigned long long)s.matched, (unsigned long long)s.used,
            (unsigned long long)s.resolve_stale_pairs, (unsigned long long)s.snapshot_failures, s.status, state.ready, state.errors, state.last_error,
            (unsigned long long)dp, (unsigned long long)du, dp > 20 && !du ? " - NO GENERATED FRAMES" : "", state.desired.backend, state.desired.frame_generation);
            // Input acceptance is not a generated-frame presentation receipt.
            logf("OFXR input detail: invalid publications %llu, missing streams %llu, queue mismatches %llu, temporal rejects %llu, invalid rejects %llu, history-gap resets %llu (per-eye); pending %u bypass %u",
                (unsigned long long)s.invalid_publications,(unsigned long long)s.resolve_missing_streams,
                (unsigned long long)s.resolve_queue_mismatches,(unsigned long long)s.temporal_rejections,
                (unsigned long long)s.invalid_rejections,(unsigned long long)gapResets,state.pending,state.bypass);
        }
    }
}
static void reset() {
    if (retire) { retire(0x475456520001ull); retire(0x475456520002ull); }
    previousFrame[0] = previousFrame[1] = 0;
}
static void guides(int eye, ID3D12Resource *output, ID3D12Resource *motion, ID3D12Resource *depth,
                   ID3D12CommandQueue *queue, ID3D12GraphicsCommandList *list, uint32_t width, uint32_t height,
                   uint32_t frame, uint32_t depthFrame, uint32_t motionFrame, uint32_t mw, uint32_t mh,
                   uint32_t dw, uint32_t dh, float nearM, float deltaMs) {
    if (!active || cfg.frameGen != 2 || !publish || eye < 0 || eye > 1 || !motion || !depth || !output ||
        !render_policy::guidesMatch(frame, depthFrame, motionFrame, mw, mh, deltaMs) || !dw || !dh ||
        !std::isfinite(nearM) || nearM <= 0 || previousFrame[eye] == frame) return;
    OFXR_DlssGuidePublicationV2 p{};
    p.stream = 0x475456520001ull + eye; p.output = output; p.motion_vectors = motion; p.depth = depth;
    p.producer_queue = queue; p.producer_command_list = list;
    p.output_width = width; p.output_height = height; p.motion_width = mw; p.motion_height = mh;
    p.depth_width = dw; p.depth_height = dh;
    // GoT AA_Velocity: this-minus-previous UV, y down. NGX: previous-minus-current pixels.
    p.scale_x = -(float)mw; p.scale_y = -(float)mh; p.jittered = 0;
    p.resource_state = D3D12_RESOURCE_STATE_COMMON; p.depth_resource_state = D3D12_RESOURCE_STATE_COMMON;
    // OFXR native DLSSG validates far > near even for an infinite projection.
    // depth_infinite retains the game projection; zero far fails native validation.
    p.camera_near = nearM; p.camera_far = fmaxf(1000.0f, nearM * 2.0f); p.depth_inverted = 1; p.depth_infinite = 1;
    p.frame_time_delta_ms = deltaMs; p.reset = previousFrame[eye] == 0 || frame - previousFrame[eye] != 2;
    if (p.reset && previousFrame[eye] && frame-previousFrame[eye] != 2) {
        ++gapResets;
        if (gapResets <= 8 || gapResets % 100 == 0) logf("OFXR history gap: eye %d previous %u current %u; resets %llu",eye,previousFrame[eye],frame,(unsigned long long)gapResets);
    }
    if (publish(&p)) { previousFrame[eye] = frame; accepted++; } else rejected++;
    if ((accepted + rejected) <= 4 || (accepted + rejected) % 600 == 0)
        logf("OFXR guides: accepted %llu rejected %llu; eye %d frame %u (does not prove generated output)", (unsigned long long)accepted, (unsigned long long)rejected, eye, frame);
}
}
