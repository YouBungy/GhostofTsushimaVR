// All filesystem fixtures are in the supplied scratch directory. The shell
// calls are replaced before runtime.h is loaded; no compositor is started.
#include "../src/win.h"
#include "../src/json.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <chrono>
static int starts=0;
static bool shellAccepts=true;
static HINSTANCE WINAPI fakeStart(HWND,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,INT) {
    ++starts;return reinterpret_cast<HINSTANCE>(INT_PTR(shellAccepts?33:2));
}
#define ShellExecuteW fakeStart
#include "../src/runtime.h"
#undef ShellExecuteW
int wmain(int argc,wchar_t** argv) {
    using namespace std::filesystem;
    assert(argc==2);
    const path tmp=absolute(argv[1]),primary=tmp/L"Steam",secondary=tmp/L"Alternate library"/L"SteamVR";
    const path manifest=secondary/L"steamxr_win64.json", vd=tmp/L"virtualdesktop-openxr.json";
    const path legacy=primary/L"steamapps"/L"common"/L"SteamVR"/L"steamxr_win64.json", paths=tmp/L"openvrpaths.vrpath";
    create_directories(manifest.parent_path());
    std::ofstream(manifest)<<"{}"; std::ofstream(vd)<<"{}";
    json::Writer j;
    j.beginObject().key("external_drivers").beginArray().str(win::utf8(tmp.wstring())).endArray()
     .key("runtime").beginArray().str("relative").str(win::utf8(secondary.wstring())).endArray().endObject();
    std::ofstream(paths)<<j.text();
    using steamvr_manifest::resolve;
    const auto registered=std::vector<std::pair<std::wstring,DWORD>>{{vd.wstring(),0},{manifest.wstring(),0}};
    assert(resolve(vd.wstring(),{},paths.wstring(),L"",primary.wstring())==manifest);
    assert(resolve(vd.wstring(),registered,L"",L"",primary.wstring())==manifest);
    assert(resolve(vd.wstring(),{},L"",secondary.wstring(),primary.wstring())==manifest);
    assert(resolve(manifest.wstring(),{},L"",L"",primary.wstring())==manifest);
    assert(path(resolve(vd.wstring(),{{manifest.wstring(),1}},L"",L"",primary.wstring()))==legacy);
    assert(!steamvr_manifest::usable(vd.wstring()));
    assert(!steamvr_manifest::usable(L"steamxr_win64.json"));
    assert(!steamvr_manifest::usable((tmp/L"steamxr_win64.json").wstring()));
    SetEnvironmentVariableW(L"XR_RUNTIME_JSON",vd.c_str());
    assert(rt::hostManifest("auto",tmp,L"").empty() && rt::activeRuntime()==vd);
    assert(!steamvr_manifest::selectForProcess((tmp/L"steamxr_win64.json").wstring()));
    assert(rt::activeRuntime()==vd);
    assert(steamvr_manifest::selectForProcess(manifest.wstring()) && rt::activeRuntime()==manifest);
    assert(rt::hostManifest("steamvr",tmp,L"")==steamvr_manifest::installed());
    assert(!rt::steamvrNeeded("virtualdesktop",false) && !rt::steamvrNeeded("auto",false));
    assert(rt::steamvrNeeded("steamvr",false) && !rt::steamvrNeeded("steamvr",true));
    const auto begin=std::chrono::steady_clock::now();
    assert(rt::startSteamVR()=="requested" && starts==1);
    shellAccepts=false;
    assert(rt::startSteamVR()=="failed" && starts==2);
    const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-begin).count();
    assert(ms<1000);
    std::printf("PASS registered/relocated steam library, OpenVR path registry, disabled/missing/relative paths, automatic VDXR and private explicit SteamVR selection. Shell requested with no compositor waits (%lld ms).\n",(long long)ms);
}
