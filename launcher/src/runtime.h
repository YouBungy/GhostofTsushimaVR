// OpenXR runtime and headset detection.
//  - scan():        the system's active runtime, the installed runtimes, and the exact manifest each vr_runtime choice
//                   resolves to (the same paths GoTVRHost's render_bridge::runtime() uses). Registry reads only.
//  - lastSession(): what GoTVRHost saw last time it ran (runtime name, headset, controller profiles) from GoTVR\host.log.
//  - probe:         an explicit, player-started check in a separate process (GoTVRLauncher.exe --probe-xr): it loads
//                   GoTVR\openxr_loader.dll, creates an instance and asks the runtime for the headset. No session, no
//                   rendering. Some runtimes (SteamVR) start when asked.
#pragma once
#include "win.h"
#include "json.h"
#include "ini.h"
#include "steamvr_manifest.h"

namespace rt {

inline std::string readJsonName(const std::wstring &manifest, const char *object) {
    std::string t; json::Value v;
    if (!win::readFile(manifest, t) || !json::parse(t, v)) return "";
    const json::Value *o = v.get(object);
    return o ? o->str("name") : "";
}

using steamvr_manifest::regValues;

// What GoTVRHost resolves vr_runtime to (mirrors render_bridge::runtime()).
inline std::wstring hostManifest(const std::string &choice, const std::wstring &modDir, const std::wstring &custom) {
    if (choice == "steamvr") return steamvr_manifest::installed();
    wchar_t pf[MAX_PATH] = {}; GetEnvironmentVariableW(L"ProgramFiles", pf, MAX_PATH);
    if (choice == "oculus") return win::join(pf, L"Oculus\\Support\\oculus-runtime\\oculus_openxr_64.json");
    if (choice == "virtualdesktop") return win::join(pf, L"Virtual Desktop Streamer\\OpenXR\\virtualdesktop-openxr.json");
    if (choice == "custom") {
        if (custom.empty()) return L"";
        if ((custom.size() > 1 && custom[1] == L':') || custom[0] == L'\\') return custom;
        return win::join(modDir, custom);
    }
    return L""; // auto: the loader's active runtime
}

// SteamVR as GoTVR's chosen runtime: started before the game when it is not running yet (owner, 16 Nov: "we need to make sure to launch
// steamvr if it isn't already running if the runtime is selected in the launcher and the player clicks play").
inline bool steamvrNeeded(const std::string &choice, bool vrserverRunning) { return choice == "steamvr" && !vrserverRunning; }
inline bool steamvrRunning() { return win::processRunning(L"vrserver.exe"); }
inline std::wstring steamvrStartup() {   // SteamVR's own starter, beside the manifest GoTVRHost uses
    const auto manifest=steamvr_manifest::installed();
    const auto exe=manifest.empty()?L"":win::join(win::parent(manifest),L"bin\\win64\\vrstartup.exe");
    return !exe.empty() && win::isFile(exe) ? exe : L"";
}
// Request SteamVR before asking Steam for the game. The host waits for the HMD.
inline std::string startSteamVR() {
    const std::wstring exe = steamvrStartup();
    HINSTANCE h = exe.empty() ? ShellExecuteW(nullptr, L"open", L"steam://rungameid/250820", nullptr, nullptr, SW_SHOWNORMAL)
                              : ShellExecuteW(nullptr, L"open", exe.c_str(), nullptr, win::parent(exe).c_str(), SW_SHOWNORMAL);
    return (INT_PTR)h<=32 ? "failed" : "requested";
}

inline std::wstring activeRuntime() {
    wchar_t overridePath[32768] = {};
    const DWORD n = GetEnvironmentVariableW(L"XR_RUNTIME_JSON", overridePath, 32768);
    if (n && n < 32768) return std::wstring(overridePath, n);
    return win::regString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\OpenXR\\1", L"ActiveRuntime");
}

// Recognize the runtime selected by the loader before making an automatic wireless query.
inline bool isVdxrManifest(const std::wstring &manifest) {
    if (manifest.empty() || !win::isFile(manifest)) return false;
    const std::wstring file = manifest.substr(manifest.find_last_of(L"\\/") + 1);
    if (!_wcsicmp(file.c_str(), L"virtualdesktop-openxr.json")) return true;
    const std::string name = readJsonName(manifest, "runtime");
    return !_stricmp(name.c_str(), "VirtualDesktopXR") || !_stricmp(name.c_str(), "VirtualDesktopXR (Bundled)") ||
           !_stricmp(name.c_str(), "VDXR");
}

inline std::string scan(const std::wstring &modDir, const std::string &choice, const std::wstring &custom) {
    json::Writer w; w.beginObject();
    std::wstring active = activeRuntime();
    w.key("active").beginObject().kv("manifest", win::utf8(active)).kv("present", !active.empty() && win::isFile(active))
        .kv("name", active.empty() ? std::string() : readJsonName(active, "runtime")).endObject();
    w.key("installed").beginArray();
    for (auto &v : regValues(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\OpenXR\\1\\AvailableRuntimes"))
        w.beginObject().kv("manifest", win::utf8(v.first)).kv("present", win::isFile(v.first)).kv("disabled", v.second != 0)
            .kv("name", readJsonName(v.first, "runtime")).endObject();
    w.endArray();
    w.key("choices").beginObject();
    for (const char *c : {"auto", "steamvr", "virtualdesktop", "oculus", "custom"}) {
        std::wstring m = std::string(c) == "auto" ? active : hostManifest(c, modDir, custom);
        w.key(c).beginObject().kv("vdxr", isVdxrManifest(m)).kv("manifest", win::utf8(m)).kv("present", !m.empty() && win::isFile(m))
            .kv("name", m.empty() ? std::string() : readJsonName(m, "runtime")).endObject();
    }
    w.endObject();
    w.kv("selected", choice);
    // Implicit API layers load into every OpenXR app (OFXR's tray layer, Cheeky's OpenXR layer, overlays...).
    w.key("implicitLayers").beginArray();
    for (HKEY root : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER})
        for (auto &v : regValues(root, L"SOFTWARE\\Khronos\\OpenXR\\1\\ApiLayers\\Implicit"))
            w.beginObject().kv("manifest", win::utf8(v.first)).kv("present", win::isFile(v.first)).kv("disabled", v.second != 0)
                .kv("scope", root == HKEY_LOCAL_MACHINE ? "machine" : "user").kv("name", readJsonName(v.first, "api_layer")).endObject();
    w.endArray();
    w.endObject();
    return w.text();
}

// host.log lines: "[t] runtime: VirtualDesktopXR 1.1.0", "[t] system: Meta Quest 3 (at most 16 layers)",
// "[t] controllers: left hand -> /interaction_profiles/oculus/touch_controller", first line has the host version.
inline std::string lastSession(const std::wstring &modDir) {
    json::Writer w; w.beginObject();
    std::wstring log = win::join(modDir, L"host.log");
    std::string t;
    if (!win::readFile(log, t)) { w.kv("found", false).endObject(); return w.text(); }
    win::FileInfo fi = win::info(log);
    std::string runtime, system, left, right, host;
    size_t pos = 0; int lines = 0;
    while (pos < t.size() && lines < 4000) {
        size_t e = t.find('\n', pos); if (e == std::string::npos) e = t.size();
        std::string line = t.substr(pos, e - pos); pos = e + 1; ++lines;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t b = line.find("] "); std::string m = b != std::string::npos ? line.substr(b + 2) : line;
        auto after = [&](const char *p) -> std::string { size_t l = strlen(p); return m.compare(0, l, p) == 0 ? m.substr(l) : std::string(); };
        std::string v;
        if (host.empty() && m.find("GoTVRHost ") != std::string::npos) { size_t k = m.find("GoTVRHost "); host = m.substr(k, m.find(' ', k + 10) - k); }
        if (!(v = after("runtime: ")).empty() && v.find("automatic") != 0 && v.find("process-local") != 0 && v.find("custom") != 0 && v.find("selected") != 0 && v.find("unknown") != 0) runtime = v;
        if (!(v = after("system: ")).empty()) { size_t p = v.find(" (at most"); system = p == std::string::npos ? v : v.substr(0, p); }
        if (!(v = after("controllers: left hand -> ")).empty()) left = v;
        if (!(v = after("controllers: right hand -> ")).empty()) right = v;
    }
    w.kv("found", true).kv("log", win::utf8(log)).kv("modified", fi.modified).kv("host", host)
        .kv("runtime", runtime).kv("system", system).kv("leftProfile", left).kv("rightProfile", right).endObject();
    return w.text();
}

} // namespace rt
