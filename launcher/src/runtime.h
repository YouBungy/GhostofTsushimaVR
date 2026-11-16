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

namespace rt {

inline std::string readJsonName(const std::wstring &manifest, const char *object) {
    std::string t; json::Value v;
    if (!win::readFile(manifest, t) || !json::parse(t, v)) return "";
    const json::Value *o = v.get(object);
    return o ? o->str("name") : "";
}

// Values of a registry key (names are manifest paths for OpenXR's AvailableRuntimes / ApiLayers keys).
inline std::vector<std::pair<std::wstring, DWORD>> regValues(HKEY root, const wchar_t *sub) {
    std::vector<std::pair<std::wstring, DWORD>> out;
    HKEY k;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) return out;
    for (DWORD i = 0;; ++i) {
        wchar_t name[2048]; DWORD nl = 2048, type = 0, data = 0, dl = sizeof data;
        LONG r = RegEnumValueW(k, i, name, &nl, nullptr, &type, (BYTE *)&data, &dl);
        if (r == ERROR_NO_MORE_ITEMS) break;
        if (r != ERROR_SUCCESS && r != ERROR_MORE_DATA) continue;
        out.push_back({std::wstring(name, nl), type == REG_DWORD ? data : 0});
    }
    RegCloseKey(k);
    return out;
}

// What GoTVRHost resolves vr_runtime to (mirrors render_bridge::runtime()).
inline std::wstring hostManifest(const std::string &choice, const std::wstring &modDir, const std::wstring &custom) {
    if (choice == "steamvr") {
        std::wstring steam = win::regString(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
        return steam.empty() ? L"" : win::join(steam, L"steamapps\\common\\SteamVR\\steamxr_win64.json");
    }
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
    std::wstring steam = win::regString(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
    std::wstring exe = steam.empty() ? L"" : win::join(steam, L"steamapps\\common\\SteamVR\\bin\\win64\\vrstartup.exe");
    return !exe.empty() && win::isFile(exe) ? exe : L"";
}
// Asks SteamVR to start and waits until its server and compositor run (at most waitMs). Returns "started", "timeout" (asked, not
// seen running in time - the game is launched anyway) or "failed" (it could not be asked).
inline std::string startSteamVR(DWORD waitMs) {
    const std::wstring exe = steamvrStartup();
    HINSTANCE h = exe.empty() ? ShellExecuteW(nullptr, L"open", L"steam://rungameid/250820", nullptr, nullptr, SW_SHOWNORMAL)
                              : ShellExecuteW(nullptr, L"open", exe.c_str(), nullptr, win::parent(exe).c_str(), SW_SHOWNORMAL);
    if ((INT_PTR)h <= 32) return "failed";
    const ULONGLONG t0 = GetTickCount64(); ULONGLONG serverAt = 0;
    while (GetTickCount64() - t0 < waitMs) {
        Sleep(250);
        if (!serverAt && steamvrRunning()) serverAt = GetTickCount64();
        if (serverAt && (win::processRunning(L"vrcompositor.exe") || GetTickCount64() - serverAt > 15000)) { Sleep(2000); return "started"; }   // the compositor is up: the headset was found
    }
    return serverAt ? "started" : "timeout";
}

inline std::wstring activeRuntime() {
    return win::regString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\OpenXR\\1", L"ActiveRuntime");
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
        w.key(c).beginObject().kv("manifest", win::utf8(m)).kv("present", !m.empty() && win::isFile(m))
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
