// Which settings folder does the mod in the game folder read?
// A release build of the mod reads GoTVR\ (gotvr.ini, GoTVRHost.exe, OFXR\profiles\...). A test build (mod/src/gotvr.cpp built with
// GOTVR_ISOLATED_VR_TEST) reads GoTVR-vr-test\ and nothing else, so that a build under test cannot disturb the release settings. The launcher
// has to edit the files the installed build reads: with a test build in the game folder, settings saved to GoTVR\ change nothing in the game.
// The test build is recognised by the folder name it carries (UTF-16 "\GoTVR-vr-test"); a release build does not contain it.
#pragma once
#include "win.h"
#include "json.h"
#include <mutex>

namespace prof {

constexpr wchar_t kRelease[] = L"GoTVR";
constexpr wchar_t kTest[] = L"GoTVR-vr-test";

inline bool carriesTestFolder(const std::string &dll) {
    static const wchar_t needle[] = L"\\GoTVR-vr-test";
    const std::string n((const char *)needle, sizeof needle - sizeof(wchar_t));
    return dll.find(n) != std::string::npos;
}

// "GoTVR" or "GoTVR-vr-test". The answer is kept until the DLL in the game folder changes.
inline std::wstring name(const std::wstring &game) {
    static std::mutex m; static std::wstring forDll, answer; static unsigned long long forSize = 0; static std::string forTime;
    const std::wstring dll = win::join(game, L"xinput1_4.dll"); const win::FileInfo i = win::info(dll);
    std::scoped_lock lock(m);
    if (!answer.empty() && forDll == dll && forSize == i.size && forTime == i.modified) return answer;
    std::string b; bool test = false;
    if (i.present && i.size < (64ull << 20) && win::readFile(dll, b)) test = carriesTestFolder(b);
    forDll = dll; forSize = i.size; forTime = i.modified; answer = test ? kTest : kRelease;
    return answer;
}
inline bool isTest(const std::wstring &game) { return name(game) != kRelease; }
inline std::wstring dir(const std::wstring &game) { return win::join(game, name(game)); }

// The folder of the OFXR layer DLL that this profile's manifest names: OFXR keeps its own ofxr_bridge.ini beside that DLL. A test profile's
// manifest points at the DLL in GoTVR\OFXR, so that file is shared; the profiles folder is not. Never outside the game folder.
inline std::wstring ofxrLayerDir(const std::wstring &game) {
    const std::wstring mine = win::join(dir(game), L"OFXR"), fallback = win::isDir(mine) && win::isFile(win::join(mine, L"ofxr_bridge.ini")) ? mine : win::join(game, L"GoTVR\\OFXR");
    std::string t; json::Value v;
    if (!win::readFile(win::join(mine, L"XR_APILAYER_OFXRBridge.json"), t) || !json::parse(t, v)) return fallback;
    const json::Value *layer = v.get("api_layer"); if (!layer || layer->type != json::Value::Object) return fallback;
    std::wstring lib = win::wide(layer->str("library_path")); if (lib.empty()) return fallback;
    for (auto &c : lib) if (c == L'/') c = L'\\';
    const bool absolute = lib.size() > 2 && (lib[1] == L':' || (lib[0] == L'\\' && lib[1] == L'\\'));
    std::wstring d = win::parent(win::fullPath(absolute ? lib : win::join(mine, lib)));
    std::wstring g = win::fullPath(game); if (!g.empty() && g.back() != L'\\') g += L'\\';
    if (d.size() <= g.size() || _wcsnicmp(d.c_str(), g.c_str(), g.size()) != 0 || !win::isDir(d)) return fallback;
    return d;
}

} // namespace prof
