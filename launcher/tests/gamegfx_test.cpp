// The game graphics settings (registry) read/save rules, under Wine: locked names, ranges, no new values, revision check.
#include "../src/gamegfx.h"
#include "../src/inifiles.h"
#include <cstdio>
static int fails = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); fails++; } } while (0)
static json::Value J(const std::string &s) { json::Value v; json::parse(s, v); return v; }
int wmain() {
    // Never exercise save/delete against the player's actual graphics key.
    const std::wstring testRoot = L"Software\\GoTVRTests\\Graphics-" + std::to_wstring(GetCurrentProcessId());
    const auto testKey = win::join(testRoot, L"Graphics");
    gamegfx::kKey = testKey.c_str();
    HKEY h = nullptr;
    const LSTATUS opened = RegCreateKeyExW(HKEY_CURRENT_USER, gamegfx::kKey, 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &h, nullptr);
    if (opened != ERROR_SUCCESS) {
        printf("Cannot create isolated graphics fixture (Windows error %ld)\n", (long)opened);
        return 1;
    }
    DWORD tq = 3, mb = 0x3f400000, lf = 1; RegSetValueExA(h, "TextureQuality", 0, REG_DWORD, (BYTE *)&tq, 4);
    RegSetValueExA(h, "MotionBlurScale", 0, REG_DWORD, (BYTE *)&mb, 4); RegSetValueExA(h, "LensFlares", 0, REG_DWORD, (BYTE *)&lf, 4); RegCloseKey(h);
    json::Value r = J(gamegfx::read());
    CHECK(r.boolean("exists")); CHECK(r.get("entries") && r.get("entries")->a.size() == 3);
    std::string rev = r.str("revision"), e, code;
    auto chg = [](const char *k, const char *v) { return J(std::string("[{\"section\":\"Graphics\",\"key\":\"") + k + "\",\"value\":\"" + v + "\"}]"); };
    CHECK(gamegfx::save(chg("LensFlares", "0"), rev, e, code).empty() && code == "invalid");                 // locked: never written
    e.clear(); code.clear(); CHECK(gamegfx::save(chg("TextureQuality", "9"), rev, e, code).empty() && code == "invalid");   // out of range
    e.clear(); code.clear(); CHECK(gamegfx::save(chg("AmbientOcclusionQuality", "0"), rev, e, code).empty() && code == "invalid");   // locked: never written
    e.clear(); code.clear(); CHECK(gamegfx::save(chg("ScreenSpaceReflections", "0"), rev, e, code).empty() && code == "invalid");
    e.clear(); code.clear(); CHECK(gamegfx::save(chg("ShadowQuality", "2"), rev, e, code).empty() && code == "invalid");    // not saved yet: not created
    e.clear(); code.clear(); CHECK(gamegfx::save(chg("TextureQuality", "1"), "stale", e, code).empty() && code == "changed");
    e.clear(); code.clear(); std::string ok = gamegfx::save(chg("TextureQuality", "1"), rev, e, code);
    CHECK(e.empty() && !ok.empty());
    std::map<std::string, DWORD> m; gamegfx::readAll(m);
    CHECK(m["TextureQuality"] == 1 && m["MotionBlurScale"] == 0x3f400000 && m["LensFlares"] == 1 && !m.count("ShadowQuality"));
    CHECK(gamegfx::find("ParticleLighting")&&gamegfx::find("ParticleLighting")->editable);
    CHECK(gamegfx::find("WaterCaustics")&&gamegfx::find("WaterCaustics")->editable);
    const auto state = svc::stateDir();
    CHECK(win::makeDirs(state));
    const auto ini = win::join(state, L"startup-fixture.ini");
    const auto backups = win::join(state, L"startup-backups");
    auto profile = [&](const char *body) { CHECK(win::writeFileAtomic(ini, std::string("[gotvr]\n") + body)); };
    auto graphics = [] { std::map<std::string, DWORD> result; gamegfx::readAll(result); return result; };

    CHECK(RegOpenKeyExW(HKEY_CURRENT_USER, gamegfx::kKey, 0, KEY_SET_VALUE, &h) == ERROR_SUCCESS);
    DWORD method = 0, quality = 0, aa = 3;
    profile("xr=4\nvr_aa=DLSS\ndlss_quality=quality\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(!graphics().count("UpscaleMethod"));
    CHECK(RegSetValueExA(h, "UpscaleMethod", 0, REG_DWORD, (BYTE *)&method, 4) == ERROR_SUCCESS);
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("UpscaleMethod") == 0 && !graphics().count("UpscaleQuality"));
    CHECK(RegSetValueExA(h, "UpscaleQuality", 0, REG_DWORD, (BYTE *)&quality, 4) == ERROR_SUCCESS);
    CHECK(RegSetValueExA(h, "AA", 0, REG_DWORD, (BYTE *)&aa, 4) == ERROR_SUCCESS);
    RegCloseKey(h);

    profile("xr=4\nplay_mode=flat\nvr_aa=dlss\ndlss_quality=quality\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("UpscaleMethod") == 0);
    profile("xr=4\nvr_aa=DLSS\ndlss_quality=quality\n");
    {
        gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e));
        auto pending = graphics();
        CHECK(pending.at("UpscaleMethod") == 1 && pending.at("UpscaleQuality") == 3 && pending.at("AA") == 3);
    }
    CHECK(graphics().at("UpscaleMethod") == 0 && graphics().at("UpscaleQuality") == 0);
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("UpscaleMethod") == 1 && graphics().at("UpscaleQuality") == 3);
    profile("xr=4\nvr_aa=DLSS\ndlss_quality=balanced\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("UpscaleQuality") == 2);
    profile("xr=4\nvr_aa=DLSS\ndlss_quality=dlaa\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    auto final = graphics();
    CHECK(final.at("UpscaleMethod") == 0 && final.at("AA") == 4 && final.at("UpscaleQuality") == 2);
    profile("xr=4\nvr_aa=DLSS\ndlss_quality=game\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics() == final);

    profile("xr=4\nvr_aa=DLSS\ndlss_quality=quality\n");
    {
        gamegfx::LaunchGraphics launch;
        CHECK(launch.prepare(ini, backups, e));
        const auto pending = graphics();
        CHECK(pending.at("AA") == 3 && pending.at("UpscaleMethod") == 1 && pending.at("UpscaleQuality") == 3);
    }
    CHECK(graphics() == final);
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("AA") == 3 && graphics().at("UpscaleMethod") == 1 && graphics().at("UpscaleQuality") == 3);
    profile("xr=4\nvr_aa=DLSS\ndlss_quality=dlaa\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    final = graphics();
    profile("xr=4\nvr_aa=taa\n");
    {
        gamegfx::LaunchGraphics launch;
        CHECK(launch.prepare(ini, backups, e));
        CHECK(graphics().at("AA") == 3 && graphics().at("UpscaleMethod") == 0);
    }
    CHECK(graphics() == final);
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("AA") == 3 && graphics().at("UpscaleQuality") == 3);
    // vr_aa = fsr: the game's own FSR (method 2) at fsr_quality - Quality when the key is not there; native = the game's FSR AA mode (5) with no
    // method; a switch back to TAA clears that mode again
    profile("xr=4\nvr_aa=FSR\nfsr_quality=balanced\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("UpscaleMethod") == 2 && graphics().at("UpscaleQuality") == 2 && graphics().at("AA") == 3);
    profile("xr=4\nvr_aa=fsr\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("UpscaleMethod") == 2 && graphics().at("UpscaleQuality") == 3);
    profile("xr=4\nvr_aa=fsr\nfsr_quality=native\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("UpscaleMethod") == 0 && graphics().at("AA") == 5 && graphics().at("UpscaleQuality") == 3);
    profile("xr=4\nvr_aa=taa\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("UpscaleMethod") == 0 && graphics().at("AA") == 3 && graphics().at("UpscaleQuality") == 3);

    CHECK(RegOpenKeyExW(HKEY_CURRENT_USER, testKey.c_str(), 0, KEY_SET_VALUE, &h) == ERROR_SUCCESS);
    DWORD smaa = 1;
    CHECK(RegSetValueExA(h, "AA", 0, REG_DWORD, (BYTE *)&smaa, 4) == ERROR_SUCCESS);
    CHECK(RegSetValueExA(h, "UpscaleMethod", 0, REG_DWORD, (BYTE *)&smaa, 4) == ERROR_SUCCESS);
    RegCloseKey(h);
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(graphics().at("AA") == 1 && graphics().at("UpscaleMethod") == 0);
    CHECK(RegOpenKeyExW(HKEY_CURRENT_USER, testRoot.c_str(), 0, KEY_READ | KEY_SET_VALUE, &h) == ERROR_SUCCESS);
    CHECK(RegSetValueExA(h, "UpscaleMethod", 0, REG_DWORD, (BYTE *)&method, 4) == ERROR_SUCCESS);
    CHECK(RegSetValueExA(h, "UpscaleQuality", 0, REG_DWORD, (BYTE *)&quality, 4) == ERROR_SUCCESS);
    profile("xr=4\nvr_aa=DLSS\ndlss_quality=quality\n");
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    DWORD rootMethod = 99, rootSize = sizeof rootMethod;
    CHECK(RegQueryValueExA(h, "UpscaleMethod", nullptr, nullptr, (BYTE *)&rootMethod, &rootSize) == ERROR_SUCCESS);
    CHECK(rootMethod == 0 && graphics().at("UpscaleMethod") == 1 && graphics().at("UpscaleQuality") == 3);

    HKEY modern = nullptr;
    CHECK(RegOpenKeyExW(HKEY_CURRENT_USER, testKey.c_str(), 0, KEY_SET_VALUE, &modern) == ERROR_SUCCESS);
    CHECK(RegDeleteValueA(modern, "UpscaleMethod") == ERROR_SUCCESS);
    CHECK(RegSetValueExA(h, "AA", 0, REG_DWORD, (BYTE *)&aa, 4) == ERROR_SUCCESS);
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(!graphics().count("UpscaleMethod"));
    CHECK(RegQueryValueExA(h, "UpscaleMethod", nullptr, nullptr, (BYTE *)&rootMethod, &rootSize) == ERROR_SUCCESS);
    CHECK(rootMethod == 0);

    const BYTE badMethod[] = "invalid";
    CHECK(RegSetValueExA(modern, "UpscaleMethod", 0, REG_SZ, badMethod, sizeof badMethod) == ERROR_SUCCESS);
    RegCloseKey(modern);
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(!graphics().count("UpscaleMethod"));
    CHECK(RegQueryValueExA(h, "UpscaleMethod", nullptr, nullptr, (BYTE *)&rootMethod, &rootSize) == ERROR_SUCCESS);
    CHECK(rootMethod == 0);

    CHECK(RegDeleteKeyW(HKEY_CURRENT_USER, testKey.c_str()) == ERROR_SUCCESS);
    { gamegfx::LaunchGraphics launch; CHECK(launch.prepare(ini, backups, e)); launch.commit(); }
    CHECK(RegQueryValueExA(h, "UpscaleMethod", nullptr, nullptr, (BYTE *)&rootMethod, &rootSize) == ERROR_SUCCESS);
    CHECK(rootMethod == 1 && graphics().at("UpscaleMethod")==1);
    CHECK(J(gamegfx::read()).str("path")=="HKCU\\"+win::utf8(testRoot));
    CHECK(RegSetValueExA(h,"TextureQuality",0,REG_DWORD,(BYTE*)&tq,4)==ERROR_SUCCESS);
    CHECK(RegSetValueExA(h,"ParticleLighting",0,REG_DWORD,(BYTE*)&lf,4)==ERROR_SUCCESS);
    CHECK(RegSetValueExA(h,"WaterCaustics",0,REG_DWORD,(BYTE*)&lf,4)==ERROR_SUCCESS);
    e.clear();code.clear();rev=J(gamegfx::read()).str("revision");
    CHECK(!gamegfx::save(chg("TextureQuality","2"),rev,e,code).empty());
    CHECK(graphics().at("TextureQuality")==2);
    e.clear();code.clear();rev=J(gamegfx::read()).str("revision");
    CHECK(!gamegfx::save(chg("ParticleLighting","0"),rev,e,code).empty());
    CHECK(graphics().at("ParticleLighting")==0);
    // DLL startup and Save use the same profile and case-insensitive INI values.
    const auto beforeText=graphics();
    {gamegfx::LaunchGraphics launch;CHECK(launch.prepareText("[GoTVR]\nxr=4\nvr_aa=dlss\ndlss_quality=balanced\n",backups,e));
        CHECK(graphics().at("UpscaleMethod")==1&&graphics().at("UpscaleQuality")==2);}
    CHECK(graphics()==beforeText); // Failed INI save must undo registry preparation.
    {gamegfx::LaunchGraphics launch;CHECK(launch.prepareText("[gotvr]\nxr=4\nvr_aa=DLSS\ndlss_quality=dlaa\n",backups,e));launch.commit();}
    CHECK(graphics().at("AA")==4&&graphics().at("UpscaleMethod")==0);
    const auto fixture=win::join(state,L"graphics-save-game");CHECK(win::makeDirs(win::join(fixture,L"GoTVR")));
    const auto file=win::join(fixture,L"GoTVR\\gotvr.ini");
    const std::string original="[gotvr]\nxr=4\nvr_aa=dlss\ndlss_quality=dlaa\nunknown_calibration=unchanged\n";
    CHECK(win::writeFileAtomic(file,original));
    const auto change=J("[{\"section\":\"gotvr\",\"key\":\"dlss_quality\",\"value\":\"quality\"}]");
    const auto beforeFailure=graphics();
    {gamegfx::LaunchGraphics launch;e.clear();code.clear();
        auto result=inifiles::save(fixture,"gotvr",change,win::sha256(original),e,code,[&](const std::string& proposed,std::string& error,std::string& errorCode){
            CHECK(launch.prepareText(proposed,backups,error));error="fixture abort before INI commit";errorCode="fixture";return false;
        });CHECK(result.empty());}
    std::string afterFailure;CHECK(win::readFile(file,afterFailure)&&afterFailure==original);CHECK(graphics()==beforeFailure);
    {gamegfx::LaunchGraphics launch;e.clear();code.clear();
        auto result=inifiles::save(fixture,"gotvr",change,win::sha256(original),e,code,[&](const std::string& proposed,std::string& error,std::string&){return launch.prepareText(proposed,backups,error);});
        CHECK(!result.empty()&&e.empty());if(!result.empty())launch.commit();}
    CHECK(graphics().at("AA")==3&&graphics().at("UpscaleMethod")==1&&graphics().at("UpscaleQuality")==3);
    CHECK(win::readFile(file,afterFailure)&&afterFailure.find("unknown_calibration=unchanged")!=std::string::npos);
    // A newly created profile must not accept a revision from another path.
    const auto rootSnapshot=graphics();const auto rootRevision=J(gamegfx::read()).str("revision");
    CHECK(RegCreateKeyExW(HKEY_CURRENT_USER,testKey.c_str(),0,nullptr,0,KEY_ALL_ACCESS,nullptr,&modern,nullptr)==ERROR_SUCCESS);
    for(const auto& item:rootSnapshot)CHECK(RegSetValueExA(modern,item.first.c_str(),0,REG_DWORD,(const BYTE*)&item.second,4)==ERROR_SUCCESS);
    RegCloseKey(modern);e.clear();code.clear();
    CHECK(gamegfx::save(chg("TextureQuality","1"),rootRevision,e,code).empty()&&code=="changed");
    CHECK(RegDeleteKeyW(HKEY_CURRENT_USER,testKey.c_str())==ERROR_SUCCESS);
    RegCloseKey(h);
    printf(fails ? "graphics tests FAILED\n" : "graphics tests passed\n");
    RegDeleteKeyW(HKEY_CURRENT_USER, testRoot.c_str());
    return fails;
}
