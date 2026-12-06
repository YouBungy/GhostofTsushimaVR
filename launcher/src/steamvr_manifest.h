// Discover the same installed x64 SteamVR runtime for the launcher and host.
#pragma once
#include "win.h"
#include "json.h"
namespace steamvr_manifest {
// Values of a registry key (names are manifest paths for OpenXR's AvailableRuntimes / ApiLayers keys).
inline std::vector<std::pair<std::wstring, DWORD>> regValues(HKEY root, const wchar_t *sub) {
    std::vector<std::pair<std::wstring, DWORD>> out;
    HKEY k;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) return out;
    for (DWORD i = 0;; ++i) {
        wchar_t name[2048]; DWORD nl = 2048, type = 0, data = 0, dl = sizeof data;
        LONG r = RegEnumValueW(k, i, name, &nl, nullptr, &type, (BYTE *)&data, &dl);
        if (r == ERROR_NO_MORE_ITEMS) break;
        if (r != ERROR_SUCCESS || nl >= 2048) continue;
        out.push_back({std::wstring(name, nl), type == REG_DWORD ? data : 0});
    }
    RegCloseKey(k);
    return out;
}


inline bool usable(const std::wstring& path) {
    const auto pos=path.find_last_of(L"\\/");
    const bool absolute=(path.size()>2 && path[1]==L':' && (path[2]==L'\\' || path[2]==L'/')) ||
                        (path.size()>2 && path[0]==L'\\' && path[1]==L'\\');
    return absolute && !_wcsicmp(path.c_str()+(pos==std::wstring::npos?0:pos+1),L"steamxr_win64.json") &&
           win::isFile(path);
}
inline std::wstring resolve(const std::wstring& active,
                            const std::vector<std::pair<std::wstring,DWORD>>& registrations,
                            const std::wstring& pathRegistry,const std::wstring& installedApp,
                            const std::wstring& steamRoot) {
    if(usable(active))return active;
    // Valve's ordered runtime paths identify the installed or selected SteamVR
    // branch even when its library is on another drive and Windows uses VDXR.
    const auto info=win::info(pathRegistry);
    if(info.present && info.size<=256*1024){
        std::string bytes;
        json::Value paths;
        if(win::readFile(pathRegistry,bytes) && json::parse(bytes,paths)){
            const auto* runs=paths.get("runtime");
            if(runs && runs->type==json::Value::Array){
                for(const auto& entry:runs->a){
                    if(entry.type!=json::Value::String)continue;
                    auto candidate=win::join(win::wide(entry.s),L"steamxr_win64.json");
                    if(usable(candidate))return candidate;
                }
            }
        }
    }
    for(const auto& v:registrations)if(!v.second && usable(v.first))return v.first;
    const auto appManifest=win::join(installedApp,L"steamxr_win64.json");
    if(usable(appManifest))return appManifest;
    return steamRoot.empty()?L"":win::join(steamRoot,L"steamapps\\common\\SteamVR\\steamxr_win64.json");
}
inline std::wstring installed() {
    wchar_t appData[32768]{};
    const auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",appData,32768);
    const auto registration=n && n<32768 ? win::join(appData,L"openvr\\openvrpaths.vrpath") : L"";
    return resolve(win::regString(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Khronos\\OpenXR\\1",L"ActiveRuntime"),
                   regValues(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Khronos\\OpenXR\\1\\AvailableRuntimes"),
                   registration,win::regString(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Steam App 250820",L"InstallLocation"),
                   win::regString(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath"));
}
inline bool selectForProcess(const std::wstring& manifest) {
    return usable(manifest) && SetEnvironmentVariableW(L"XR_RUNTIME_JSON",manifest.c_str());
}
} // namespace steamvr_manifest
