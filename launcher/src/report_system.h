#pragma once
#include "services.h"
#include "runtime.h"
#include "ofxr_manual.h"

// Report-time inventory, not an XR probe or evidence of the rendering adapter.
// Never opens the headset/runtime or loads a companion DLL.
namespace report_system {
inline std::string snapshot(const std::wstring &game, const std::string &os) {
    const auto dir = prof::dir(game);
    const auto settings = win::join(dir, L"gotvr.ini");
    wchar_t choice[64]{}, custom[32768]{};
    GetPrivateProfileStringW(L"gotvr", L"vr_runtime", L"auto", choice, 64, settings.c_str());
    GetPrivateProfileStringW(L"gotvr", L"xr_runtime_json", L"", custom, 32768, settings.c_str());
    json::Writer w; w.beginObject().kvInt("schema", 1)
        .kv("scope", "Current Windows inventory when this report was created; not proof of the failed session's active GPU/runtime/settings")
        .kv("windows", os);
    const auto cpu = win::regString(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"ProcessorNameString");
    const auto vendor = win::regString(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"VendorIdentifier");
    w.key("cpu").beginObject().kv("name", win::utf8(cpu)).kv("vendor", win::utf8(vendor))
        .kvInt("logicalProcessors", GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)).endObject();
    MEMORYSTATUSEX memory{sizeof memory}; const bool haveMemory = GlobalMemoryStatusEx(&memory) != FALSE;
    w.key("memory").beginObject().kv("known", haveMemory);
    if (haveMemory) w.kvInt("physicalTotalMb", memory.ullTotalPhys >> 20)
        .kvInt("physicalAvailableMb", memory.ullAvailPhys >> 20).kvInt("loadPercent", memory.dwMemoryLoad);
    w.endObject().key("graphics").raw(svc::gpuJson())
        .key("openxr").raw(rt::scan(dir, win::utf8(choice), custom));
    const auto manifest=win::join(dir,L"OFXR\\XR_APILAYER_OFXRBridge.json");
    const auto privateOfxr=ofxr_manual::inspect(manifest);
    const bool privateReady=ofxr_manual::readyIn(privateOfxr,prof::ofxrLayerDir(game));
    w.key("ofxrDiscovery").beginObject().kv("privateReady",privateReady).kv("privateVersion",privateOfxr.version);
    if (!privateReady) {
        const auto manual=ofxr_manual::discover(game);
        w.kv("manualDetected",manual.registered).kv("manualReadyToCopy",manual.ready)
            .kv("manualVersion",manual.version).kv("reason",manual.reason);
    }
    w.endObject();
    w.key("files").beginObject();
    svc::fileJson(w, "game", win::join(game, svc::kGameExe), true);
    svc::fileJson(w, "mod", win::join(game, L"xinput1_4.dll"), true);
    svc::fileJson(w, "host", win::join(dir, svc::kHostExe), true);
    svc::fileJson(w, "openxrLoader", win::join(dir, L"openxr_loader.dll"), true);
    svc::fileJson(w, "cheekyHost", win::join(game, L"CheekyFoveatedDLSS\\CheekyFoveatedDLSSHost.dll"), true);
    svc::fileJson(w, "cheekyRuntime", win::join(game, L"CheekyFoveatedDLSS\\CheekyFoveatedDLSSRuntime.dll"), true);
    svc::fileJson(w, "ofxrLayer", win::join(prof::ofxrLayerDir(game), L"XR_APILAYER_XRFrameBridge_diagnostic.dll"), true);
    for (const char *name : {"dxgi.dll", "version.dll", "d3d12.dll", "winmm.dll"})
        svc::fileJson(w, name, win::join(game, win::wide(name)), true);
    w.endObject().endObject(); return w.text();
}
}
