// Passive headset detection (no runtime is started): the VR devices Windows currently sees (USB / PnP names and IDs),
// the VR services that are running, the newest headset named in SteamVR's own log, and GoTVRHost's last session.
// The UI combines these with an explicit headset check (probe.h) and polls this every few seconds, so plugging a headset in
// switches the launcher's controller guide and resolution steps.
#pragma once
#include "win.h"
#include "json.h"
#include "runtime.h"
#include <setupapi.h>

namespace detect {

inline std::string lowerA(std::string s) { for (auto &c : s) c = (char)tolower((unsigned char)c); return s; }

// Devices whose hardware ID or name points at a VR headset. Vendor IDs are the evidence that counts: Meta 2833, Valve 28DE,
// Sony 054C (PS VR2 - Sony's VID is shared with the DualSense, so a Sony device also needs a "vr2" / "playstation vr" name).
// Names alone are accepted only as full product names (Quest, Oculus, Valve Index, Steam Frame, Pimax, Dream Air): a bare "vr2"
// substring matched other peripherals and made a Quest 3 (over Virtual Desktop, no USB device at all) read as a PS VR2.
// Each device carries "vendor": which maker its hardware ID proves, so the UI can rank a proven device above a named one.
inline void usbDevices(json::Writer &w) {
    w.key("devices").beginArray();
    HDEVINFO set = SetupDiGetClassDevsW(nullptr, nullptr, nullptr, DIGCF_ALLCLASSES | DIGCF_PRESENT);
    if (set != INVALID_HANDLE_VALUE) {
        SP_DEVINFO_DATA d; d.cbSize = sizeof d; int listed = 0;
        for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &d) && listed < 40; ++i) {
            wchar_t name[512] = {}, hw[1024] = {};
            if (!SetupDiGetDeviceRegistryPropertyW(set, &d, SPDRP_FRIENDLYNAME, nullptr, (PBYTE)name, sizeof name - 2, nullptr))
                SetupDiGetDeviceRegistryPropertyW(set, &d, SPDRP_DEVICEDESC, nullptr, (PBYTE)name, sizeof name - 2, nullptr);
            SetupDiGetDeviceRegistryPropertyW(set, &d, SPDRP_HARDWAREID, nullptr, (PBYTE)hw, sizeof hw - 4, nullptr);
            std::string n = win::utf8(name), h = win::utf8(hw), ln = lowerA(n), lh = lowerA(h);
            const bool meta = lh.find("vid_2833") != std::string::npos, valve = lh.find("vid_28de") != std::string::npos;
            const bool sonyVid = lh.find("vid_054c") != std::string::npos;
            const bool psvr2Name = ln.find("playstation vr") != std::string::npos || ln.find("ps vr2") != std::string::npos || ln.find("psvr2") != std::string::npos || ln.find("psvr 2") != std::string::npos;
            const bool sony = sonyVid && psvr2Name;
            const bool vrName = ln.find("quest") != std::string::npos || ln.find("oculus") != std::string::npos || ln.find("valve index") != std::string::npos ||
                                ln.find("index hmd") != std::string::npos || ln.find("steam frame") != std::string::npos || psvr2Name ||
                                ln.find("beyond") != std::string::npos || ln.find("pimax") != std::string::npos || ln.find("dream air") != std::string::npos;
            if (!meta && !valve && !sony && !vrName) continue;
            const char *vendor = meta ? "meta" : valve ? "valve" : sony ? "sony" : "";
            w.beginObject().kv("name", n).kv("hardwareId", h).kv("vendor", vendor).endObject(); ++listed;
        }
        SetupDiDestroyDeviceInfoList(set);
    }
    w.endArray();
}

inline void services(json::Writer &w) {
    static const struct { const wchar_t *exe; const char *what; } k[] = {
        {L"vrserver.exe", "steamvr"}, {L"VirtualDesktop.Streamer.exe", "virtualdesktop"}, {L"OVRServer_x64.exe", "metalink"},
        {L"PimaxClient.exe", "pimax"}, {L"PiServiceLauncher.exe", "pimax"}, {L"pi_server.exe", "pimax"}, {L"PlayStationVR2App.exe", "psvr2app"},
    };
    w.key("services").beginArray();
    for (auto &e : k) if (win::processRunning(e.exe)) w.str(e.what);
    w.endArray();
}

// The newest headset named in SteamVR's server log (Steam\logs\vrserver.txt), with where in the file it was found.
inline void steamvrLog(json::Writer &w) {
    std::wstring steam = win::regString(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
    std::wstring log = steam.empty() ? L"" : win::join(steam, L"logs\\vrserver.txt");
    std::string t; win::FileInfo fi = win::info(log);
    w.key("steamvrLog").beginObject().kv("found", fi.present);
    if (fi.present && win::readFile(log, t)) {
        if (t.size() > (512u << 10)) t = t.substr(t.size() - (512u << 10));
        std::string lt = lowerA(t);
        static const char *names[] = {"beyond 2e", "beyond 2", "beyond2", "steam frame", "valve index", "index hmd", "playstation vr2", "ps vr2", "psvr2", "dream air", "crystal super", "crystal light", "pimax crystal", "pimax", "quest 3s", "quest 3", "quest 2", "quest pro", "meta quest"};
        size_t best = std::string::npos; std::string bestName;
        for (auto n : names) {
            for(size_t p=lt.rfind(n);p!=std::string::npos;p=p?lt.rfind(n,p-1):std::string::npos){
                // "Valve Index Controller" in a recent SteamVR event identifies a hand.
                if(lt.compare(p+strlen(n),11," controller")==0)continue;
                if(best==std::string::npos||p>best){best=p;bestName=n;}
                break;
            }
        }
        w.kv("modified", fi.modified).kv("model", bestName).kvInt("ageSec", (int)fi.ageSeconds());
    }
    w.endObject();
}

// Wireless headsets have no headset USB node. Streamer remembers the model even
// before GoTVR's first session. This record describes a previous connection.
inline void lastVirtualDesktopHeadset(json::Writer &w) {
    wchar_t dir[MAX_PATH] = {};
    const DWORD n = GetEnvironmentVariableW(L"ProgramData", dir, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    const auto file = win::join(dir, L"Virtual Desktop\\StreamerSettings.json");
    const auto fi = win::info(file);
    std::string text;
    json::Value settings;
    if (!fi.present || fi.size > (256u << 10) || !win::readFile(file, text)) return;
    if (text.compare(0, 3, "\xef\xbb\xbf") == 0) text.erase(0, 3);
    if (!json::parse(text, settings)) return;
    const auto model = settings.str("DeviceName"), stamp = settings.str("LastConnectDate");
    if (!model.empty() && model.size() <= 128 && !stamp.empty() && stamp.size() <= 64)
        w.key("lastVirtualDesktop").beginObject().kv("model", model).kv("connection", stamp).endObject();
}

inline std::string headset(const std::wstring &modDir) {
    json::Writer w; w.beginObject();
    lastVirtualDesktopHeadset(w);
    usbDevices(w);
    services(w);
    steamvrLog(w);
    w.key("lastSession").raw(rt::lastSession(modDir));
    w.endObject();
    return w.text();
}

} // namespace detect
