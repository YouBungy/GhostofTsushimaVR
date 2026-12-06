// Companion install / restore, INI files, last-session and probe plumbing (Windows exe under Wine; fake folders only).
#include "../src/services.h"
#include "../src/runtime.h"
#include "../src/probe.h"
#include "../src/companions.h"
#include "../src/inifiles.h"
#include <cstdio>
#include "../../mod/src/ofxr_overlay.h"
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static void put(const std::wstring &p, const std::string &d) { win::makeDirs(win::parent(p)); win::writeFileAtomic(p, d); }
static std::string get(const std::wstring &p) { std::string d; win::readFile(p, d); return d; }
static json::Value J(const std::string &t) { json::Value v; if (!json::parse(t, v)) printf("bad json: %.200s\n", t.c_str()); return v; }

int wmain(int argc, wchar_t **argv) {
    if (argc >= 4 && !wcscmp(argv[1], L"--probe-xr")) return probe::child(argv[2], argv[3]);
    // The newest upstream build may be a prerelease. Exclude optional assets, drafts and duplicate tags.
    const auto feed=J(R"([{"tag_name":"old","published_at":"2026-10-20","assets":[{"name":"OFXR-Bridge-0.3-v994.zip"}]},
      {"tag_name":"optional","published_at":"2026-12-02","assets":[{"name":"OFXR-RIFE-runtime.zip"}]},
      {"tag_name":"new","prerelease":true,"published_at":"2026-12-01","assets":[{"name":"symbols.zip"},{"name":"OFXR-BRIDGE-0.4.0-v1185.zip"}]},
      {"tag_name":"unpublished","draft":true,"published_at":"2026-12-07","assets":[{"name":"OFXR-BRIDGE-next.zip"}]}])");
    const auto *latest=comp::latestStandalone(feed,"ofxr");
    CHECK(latest && latest->str("tag_name")=="new");
    CHECK(latest && comp::ofxrBuild(comp::standalone(*latest,"ofxr")->str("name"))=="1185");
    CHECK(comp::ofxrBuild("OFXR-BRIDGE-0.3.3-v994.zip")=="994");
    CHECK(comp::ofxrBuild("release.zip").empty() && comp::ofxrBuild("name-v12oops.zip").empty());
    CHECK(comp::latestStandalone(J("[]"),"ofxr")==nullptr);
    std::wstring root = win::exeDir(), zips = win::join(root, L"zips"), work = win::join(root, L"work");
    std::wstring game = win::join(root, L"cgame");
    put(win::join(game, L"GhostOfTsushima.exe"), "MZ");
    std::wstring ofxr = win::join(game, L"GoTVR\\OFXR"), cheeky = win::join(game, L"CheekyFoveatedDLSS");
    put(win::join(ofxr, L"XR_APILAYER_XRFrameBridge_diagnostic.dll"), "old layer");
    put(win::join(ofxr, L"XR_APILAYER_OFXRBridge.json"), "{\"api_layer\":{\"name\":\"XR_APILAYER_OFXRBridge\",\"library_path\":\".\\\\XR_APILAYER_XRFrameBridge_diagnostic.dll\",\"implementation_version\":\"773\"}}");
    put(win::join(ofxr, L"ofxr_bridge.ini"), "[ofxr]\r\nenabled=0\r\nbackend=nvidia\r\n");
    put(win::join(cheeky, L"CheekyFoveatedDLSSHost.dll"), "host old");
    put(win::join(cheeky, L"CheekyFoveatedDLSSRuntime.dll"), "runtime old CheekyRuntime_BeginHostAfwV1");
    put(win::join(cheeky, L"CheekyFoveatedDLSS.ini"), "[CheekyFoveatedDLSS]\nSchemaVersion=1\nFgEnabled=0\nEnabled=1\n");
    put(win::join(cheeky, L"Vulkan\\Cheeky.json"), "{\"old\":1}");
    put(win::join(game, L"dxgi.dll"), "Cheeky loader old");
    auto none = [](const std::string &, unsigned long long, unsigned long long) {};
    { // An archive without the guide/interpolation dependencies must not half-update the layer.
        std::string err;
        const auto result=comp::installArchive("ofxr","0.3.3-nightly-v994","OFXR-BRIDGE-0.3.3-v994.zip","x",
            win::join(zips,L"ofxr_incomplete.zip"),work,game,none,err);
        CHECK(result.empty() && err.find("missing")!=std::string::npos);
        CHECK(get(win::join(ofxr,L"XR_APILAYER_XRFrameBridge_diagnostic.dll"))=="old layer");
        CHECK(get(win::join(ofxr,L"ofxr_bridge.ini"))=="[ofxr]\r\nenabled=0\r\nbackend=nvidia\r\n");
    }

    // detection
    json::Value c = J(comp::inspect(game));
    CHECK(!c.get("ofxr")->boolean("installed") && c.get("ofxr")->str("version") == "v773"); // incomplete fixture
    CHECK(c.get("cheeky")->boolean("installed") && c.get("cheeky")->boolean("gotvrAfwBuild") && c.get("cheeky")->str("loader") == "dxgi.dll");

    { // The modern bridge reads numeric [ofxr] settings; keep both file formats and never create an app override early.
        const auto p=win::join(root,L"fresh-profile"), g=win::join(p,L"ofxr-bridge.ini");
        const auto app=win::join(p,L"Profiles\\GoTVRHost.exe.ini");
        put(g,comp::kOfxrProfileSettings);
        CHECK(GetPrivateProfileIntW(L"ofxr",L"overlay_enabled",1,g.c_str())==0);
        CHECK(GetPrivateProfileIntW(L"ofxr",L"overlay_position",6,g.c_str())==0);
        CHECK(ofxr_overlay::prepare(p.c_str()) && !win::isFile(app));
        put(g,"[ofxr]\r\ntriple_frame_gen=1\r\n[route.ofxr]\r\npreset=2\r\n");
        CHECK(ofxr_overlay::prepare(p.c_str()) && !win::isFile(app));
        CHECK(GetPrivateProfileIntW(L"ofxr",L"triple_frame_gen",0,g.c_str())==1);
        const std::string custom="[ofxr]\r\noverlay_enabled=1\r\noverlay_position=4\r\n";
        put(g,custom);
        put(app,"[ofxr]\r\nframe_generation=2\r\n");
        CHECK(ofxr_overlay::prepare(p.c_str()) && get(g)==custom);
        CHECK(GetPrivateProfileIntW(L"ofxr",L"overlay_position",0,app.c_str())==4);
        CHECK(GetPrivateProfileIntW(L"ofxr",L"frame_generation",0,app.c_str())==2);
        put(app,"[ofxr]\r\noverlay_enabled=0\r\noverlay_position=6\r\n");
        const auto before=get(app);
        CHECK(ofxr_overlay::prepare(p.c_str()) && get(app)==before);
    }
    {
        const auto manualRoot=win::join(root,L"manual-game"), source=win::join(manualRoot,L"ofxr");
        const auto provider=win::join(source,ofxr_manual::layerFile);
        const auto manifest=win::join(source,L"XR_APILAYER_OFXRBridge_manual-15204-5688593.json");
        put(provider,get(win::join(root,L"ofxr-fixture.dll")));
        put(manifest,"{\"api_layer\":{\"name\":\"XR_APILAYER_OFXRBridge\",\"library_path\":\"XR_APILAYER_XRFrameBridge_diagnostic.dll\",\"implementation_version\":\"1185\"}}");
        CHECK(!ofxr_manual::inspect(manifest).ready); // missing D3D12 dependencies
        for (auto *name : ofxr_manual::support) put(win::join(source,name),"fixture");
        auto manual=ofxr_manual::inspect(manifest);
        CHECK(manual.ready && manual.version=="1185");
        const auto x86=win::join(source,L"XR_APILAYER_OFXRBridge_x86-15204-5688593.json");
        put(x86,get(manifest)); // prove the 32-bit registration is excluded even if its fixture contents look valid
        CHECK(!ofxr_manual::selectRegistered({}, {x86}).ready);
        auto found=ofxr_manual::selectRegistered({}, {x86,manifest});
        CHECK(found.ready && found.version=="1185");
        CHECK(ofxr_manual::selectRegistered({}, {manifest,x86}).ready);
        CHECK(ofxr_manual::discover(manualRoot).ready); // unpacked upstream folder
        std::string dll=get(provider), changed=dll;
        DWORD dosOffset=0;
        if (dll.size()>=0x40) memcpy(&dosOffset,dll.data()+0x3c,sizeof dosOffset);
        if (dosOffset && size_t(dosOffset)+6<changed.size()) {
            changed[dosOffset+4]=0x4c; changed[dosOffset+5]=1;
            CHECK(!ofxr_manual::hasProvider(changed)); // x86
        } else CHECK(false);
        const auto symbol=dll.find("OFXR_PublishDlssGuidesV2");
        if (symbol!=dll.npos) { changed=dll; changed[symbol]='X'; CHECK(!ofxr_manual::hasProvider(changed)); }
        else CHECK(false);
        const std::string sourceIni="[ofxr]\r\noverlay_enabled=1\r\ntriple_frame_gen=1\r\n";
        put(win::join(source,L"ofxr_bridge.ini"),sourceIni);
        put(win::join(source,L"unrelated.dll"),"fixture");
        const wchar_t testMarker[]=L"\\GoTVR-vr-test";
        put(win::join(manualRoot,L"xinput1_4.dll"),std::string((const char*)testMarker,sizeof testMarker));
        std::string err;
        const auto ready=J(comp::useManualOfxr(manualRoot,manual,err));
        CHECK(err.empty() && ready.boolean("installed") && ready.str("version")=="v1185");
        CHECK(get(win::join(source,L"ofxr_bridge.ini"))==sourceIni);
        CHECK(!win::isFile(win::join(manualRoot,L"GoTVR\\OFXR\\unrelated.dll")));
        CHECK(win::isFile(win::join(manualRoot,L"GoTVR-vr-test\\OFXR\\XR_APILAYER_OFXRBridge.json")));
        CHECK(get(win::join(manualRoot,L"GoTVR-vr-test\\OFXR\\profiles\\ofxr-bridge.ini"))==comp::kOfxrProfileSettings);
        CHECK(!win::isFile(win::join(manualRoot,L"GoTVR-vr-test\\OFXR\\profiles\\Profiles\\GoTVRHost.exe.ini")));
        CHECK(!win::isFile(win::join(manualRoot,L"GoTVR-vr-test\\gotvr.ini")));
    }
    // unsafe archive is refused
    { std::vector<std::wstring> f; std::string e; CHECK(!zip::extract(win::join(zips, L"evil.zip"), win::join(work, L"evil"), f, e)); CHECK(e.find("unsafe") != std::string::npos); }

    // OFXR with a bad checksum list: nothing changes
    std::string e;
    std::string r = comp::installArchive("ofxr", "v0.3.3", "OFXR-BRIDGE-0.3.3-v800.zip", "x", win::join(zips, L"ofxr_badsum.zip"), work, game, none, e);
    CHECK(r.empty() && e.find("checksum") != std::string::npos);
    CHECK(get(win::join(ofxr, L"XR_APILAYER_XRFrameBridge_diagnostic.dll")) == "old layer");

    // OFXR install: DLLs replaced (old backed up), manifest version 800, settings ini kept, tray not copied
    e.clear();
    r = comp::installArchive("ofxr", "v0.3.3", "OFXR-BRIDGE-0.3.3-v800.zip", "x", win::join(zips, L"ofxr.zip"), work, game, none, e);
    CHECK(e.empty()); if (!e.empty()) printf("  %s\n", e.c_str());
    json::Value o = J(r);
    CHECK(get(win::join(ofxr, L"XR_APILAYER_XRFrameBridge_diagnostic.dll")) == "new XR_APILAYER_XRFrameBridge_diagnostic.dll");
    CHECK(get(win::join(ofxr, L"ofxr_bridge.ini")) == "[ofxr]\r\nenabled=0\r\nbackend=nvidia\r\n");
    CHECK(!win::isFile(win::join(ofxr, L"OFXRBridgeTray.exe")));
    CHECK(win::isFile(win::join(ofxr, L"profiles\\ofxr-bridge.ini")));
    CHECK(J(comp::inspect(game)).get("ofxr")->str("version") == "v800");
    CHECK(J(comp::inspect(game)).get("ofxr")->get("filesPresent")->n == 7);
    std::wstring ob = win::wide(o.str("backupDir"));
    CHECK(get(win::join(ob, L"GoTVR\\OFXR\\XR_APILAYER_XRFrameBridge_diagnostic.dll")) == "old layer");

    // Cheeky: GoTVR AFW build needs confirmation (checked in install(); installArchive is the confirmed path)
    std::string code; e.clear();
    // Cheeky is pinned to v0.6.3: any other tag is refused even if it is in the release cache
    { std::lock_guard<std::mutex> g(comp::cacheLock()); comp::cache()["cheeky"] = {{"v0.7.0", "CheekyFoveatedDLSS-0.7.0-Standalone-release.zip", "https://github.com/x", "sha256:" + std::string(64, 'a'), 1},
                                                                                    {"v0.6.3", "CheekyFoveatedDLSS-0.6.3-Standalone-release.zip", "https://github.com/x", "sha256:" + std::string(64, 'a'), 1}}; }
    r = comp::install("cheeky", "v0.7.0", game, false, none, e, code);
    CHECK(r.empty() && code.empty() && !e.empty());
    e.clear();
    r = comp::install("cheeky", "v0.6.3", game, false, none, e, code);   // right tag, wrong file: refused before any download
    CHECK(r.empty() && code.empty() && e.find("not the file GoTVR is pinned to") != std::string::npos);
    e.clear();
    { std::lock_guard<std::mutex> g(comp::cacheLock()); comp::cache()["cheeky"] = {{"v0.6.3", "CheekyFoveatedDLSS-0.6.3-Standalone-release.zip", "https://github.com/x", "sha256:ac8b031f101e3f4043cf1b8a1a4d2dffb88d9c4ac04f096964343477d69d5752", 1}}; }
    r = comp::install("cheeky", "v0.6.3", game, false, none, e, code);
    CHECK(r.empty() && code == "confirm");
    e.clear();
    r = comp::installArchive("cheeky", "v0.7.0", "CheekyFoveatedDLSS-0.7.0-Standalone-release.zip", "x", win::join(zips, L"cheeky.zip"), work, game, none, e);
    CHECK(e.empty()); if (!e.empty()) printf("  %s\n", e.c_str());
    CHECK(get(win::join(cheeky, L"CheekyFoveatedDLSSRuntime.dll")) == "runtime NEW 0.7.0");
    CHECK(get(win::join(cheeky, L"CheekyFoveatedDLSS.ini")) == "[CheekyFoveatedDLSS]\nSchemaVersion=1\nFgEnabled=0\nEnabled=1\n");
    CHECK(get(win::join(cheeky, L"Vulkan\\Cheeky.json")) == "{\"old\":1}");
    CHECK(get(win::join(game, L"dxgi.dll")) == "Cheeky loader NEW");
    CHECK(!win::isFile(win::join(game, L"version.dll")));   // no loader added
    CHECK(!comp::g_cheekySetup.empty());
    // restore puts the GoTVR build back
    e.clear(); r = comp::restore("cheeky", game, e);
    CHECK(e.empty()); CHECK(get(win::join(cheeky, L"CheekyFoveatedDLSSRuntime.dll")) == "runtime old CheekyRuntime_BeginHostAfwV1");
    CHECK(get(win::join(game, L"dxgi.dll")) == "Cheeky loader old");

    // INI files: Cheeky (LF) one key, revision, section; gotvr [controls]
    json::Value ci = J(inifiles::read(game, "cheeky", e));
    CHECK(ci.boolean("exists") && ci.str("newline") == "LF");
    std::string before = get(win::join(cheeky, L"CheekyFoveatedDLSS.ini"));
    json::Value ch = J("[{\"section\":\"CheekyFoveatedDLSS\",\"key\":\"FgEnabled\",\"value\":\"1\"}]");
    e.clear(); code.clear(); r = inifiles::save(game, "cheeky", ch, ci.str("revision"), e, code);
    CHECK(e.empty()); CHECK(get(win::join(cheeky, L"CheekyFoveatedDLSS.ini")) == "[CheekyFoveatedDLSS]\nSchemaVersion=1\nFgEnabled=1\nEnabled=1\n");
    e.clear(); code.clear(); inifiles::save(game, "cheeky", ch, ci.str("revision"), e, code);
    CHECK(code == "changed");
    put(win::join(game, L"GoTVR\\gotvr.ini"), "[gotvr]\r\nxr=4\r\n[controls]\r\nbind_a=1\r\n");
    json::Value gi = J(inifiles::read(game, "gotvr", e));
    e.clear(); code.clear();
    inifiles::save(game, "gotvr", J("[{\"section\":\"controls\",\"key\":\"bind_a\",\"value\":\"2\"},{\"section\":\"gotvr\",\"key\":\"xr\",\"value\":\"2\"}]"), gi.str("revision"), e, code);
    CHECK(e.empty()); CHECK(get(win::join(game, L"GoTVR\\gotvr.ini")) == "[gotvr]\r\nxr=2\r\n[controls]\r\nbind_a=2\r\n");
    CHECK(J(inifiles::list(game)).a.size() == 5);

    // last session from a copy of a real host.log
    if (argc > 1) {
        put(win::join(game, L"GoTVR\\host.log"), get(argv[1]));
        json::Value ls = J(rt::lastSession(win::join(game, L"GoTVR")));
        printf("last session: runtime=%s system=%s left=%s host=%s\n", ls.str("runtime").c_str(), ls.str("system").c_str(), ls.str("leftProfile").c_str(), ls.str("host").c_str());
        CHECK(!ls.str("system").empty() && !ls.str("runtime").empty());
    }
    // runtime scan answers (no OpenXR runtimes under Wine)
    CHECK(J(rt::scan(win::join(game, L"GoTVR"), "auto", L"")).get("choices") != nullptr);
    // probe plumbing: the child runs and reports a missing loader as JSON
    std::string pe; std::string pr = probe::run(win::join(game, L"GoTVR"), L"", pe, 20000);
    printf("probe: %s %s\n", pr.c_str(), pe.c_str());
    CHECK(pe.empty() && J(pr).str("error").find("openxr_loader") != std::string::npos);

    printf(fails ? "%d FAILED\n" : "all companion/runtime/ini-file tests passed\n", fails);
    return fails != 0;
}
