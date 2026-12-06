// The problem report (report.h) against a fake game folder - never the real one. Windows exe; run under Wine or Windows.
#include "../src/report.h"
#include <cstdio>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static void put(const std::wstring &p, const std::string &d) { win::makeDirs(win::parent(p)); win::writeFileAtomic(p, d); }
static json::Value J(const std::string &t) { json::Value v; if (!json::parse(t, v)) printf("bad json: %s\n", t.c_str()); return v; }
static std::map<std::string, std::string> unzip(const std::string &zip) {
    std::map<std::string, std::string> out; mz_zip_archive z; memset(&z, 0, sizeof z);
    if (!mz_zip_reader_init_mem(&z, zip.data(), zip.size(), 0)) return out;
    for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&z); ++i) { mz_zip_archive_file_stat st; if (!mz_zip_reader_file_stat(&z, i, &st)) continue;
        size_t n = 0; void *p = mz_zip_reader_extract_to_heap(&z, i, &n, 0); if (p) { out[st.m_filename] = std::string((const char *)p, n); mz_free(p); } }
    mz_zip_reader_end(&z); return out;
}
static bool has(const std::string &t, const std::string &w) { return t.find(w) != std::string::npos; }

int wmain() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const std::wstring registryRoot = L"Software\\GoTVRTests\\Report-" + std::to_wstring(GetCurrentProcessId());
    const std::wstring registryKey = registryRoot + L"\\Graphics";
    gamegfx::kKey = registryKey.c_str(); // Never query/change the player's graphics profile in fixtures.
    const std::wstring root = win::exeDir(), game = win::join(root, L"reportgame\\Ghost of Tsushima DIRECTOR'S CUT"), mod = win::join(game, L"GoTVR");
    const report::Private me = report::whoAmI();
    CHECK(me.profile.size() > 3 && !me.user.empty());

    // 1 redaction: the profile path in every spelling, the user folder, the computer name; nothing else
    {   report::Private p{"C:\\Us" "ers\\Jin Sakai", "Jin Sakai", "TSUSHIMA-PC"};
        std::string t = "loaded C:\\Us" "ers\\Jin Sakai\\AppData\\Local\\x.dll and c:/us" "ers/jin sakai/Documents/a.ini; json \"C:\\\\Us" "ers\\\\Jin Sakai\\\\b\"; host tsushima-pc; D:\\Us" "ers\\Jin Sakai\\c; Jin stands; E:\\Steam" "Library\\game";
        report::redact(t, p);
        CHECK(!has(t, "Sakai") && !has(t, "sakai") && !has(t, "TSUSHIMA-PC") && !has(t, "tsushima-pc"));
        CHECK(has(t, "%USERPROFILE%\\AppData\\Local\\x.dll") && has(t, "%USERPROFILE%/Documents/a.ini") && has(t, "\"%USERPROFILE%\\\\b\"") && has(t, "host <pc>") && has(t, "D:\\Us" "ers\\<user>\\c"));
        CHECK(has(t, "Jin stands") && has(t, "E:\\Steam" "Library\\game"));
        std::string u = "nothing private here"; report::redact(u, p); CHECK(u == "nothing private here");
        report::Private shortPc{"C:\\Us" "ers\\ab", "ab", "PC"}; std::string v = "the PC and the ab test C:\\Us" "ers\\ab\\x"; report::redact(v, shortPc); CHECK(v == "the PC and the ab test %USERPROFILE%\\x");   // short names only in paths
        std::string w = "AAAA"; report::replaceNoCase(w, "aa", "b"); CHECK(w == "bb"); std::string e; report::replaceNoCase(e, "x", "y"); CHECK(e.empty());
    }
    // 2 crash lines: only the end of the log, only crash / freeze lines, long ones cut
    {   std::string log = "[1] start\r\n[2] CRASH (first chance - the game may still handle it): code c0000005 thread 4 at game+0x59eb30 reading 0000000000000010 | stack: game+0x1\r\n[3] fine\r\n[4] HANG: GameTick has not run for 4000 ms\r\n[5] end\r\n";
        auto l = report::crashLines(log); CHECK(l.size() == 2 && has(l[0], "c0000005") && has(l[1], "HANG:"));
        CHECK(report::crashLines("[1] all good\r\n[2] the word crash in lower case is not one\r\n").empty());
        std::string many; for (int i = 0; i < 30; ++i) many += "[9] CRASH: n" + std::to_string(i) + "\n"; CHECK(report::crashLines(many).size() == 8 && has(report::crashLines(many).back(), "n29"));
        std::string big = "[1] CRASH: " + std::string(2000, 'x') + "\n"; CHECK(report::crashLines(big)[0].size() < 620);
    }
    // 3 a session with a crash note
    put(win::join(game, L"GhostOfTsushima.exe"), "MZ fake");
    put(win::join(game, L"xinput1_4.dll"), "MZ release mod");
    put(win::join(mod, L"GoTVRHost.exe"), "MZ host");
    const std::string priv = me.profile + "\\AppData\\Local\\secret.dll";
    put(win::join(mod, L"gotvr.log"), "[10] GoTVR start, loaded " + priv + "\r\n[20] CRASH (first chance - the game may still handle it): code c0000005 thread 7 at game+0x74e4f0 reading 0000000000000000 | stack: game+0x4c516b\r\n");
    put(win::join(mod, L"host.log"), "[11] host attached; " + priv + "\r\n[21] exit (game alive=0)\r\n");
    put(win::join(mod, L"gotvr.prev.log"), "[1] the session before\r\n");
    put(win::join(mod, L"gotvr.ini"), "[gotvr]\r\nxr=4\r\nxr_runtime_json=" + me.profile + "\\rt.json\r\n");
    put(win::join(mod, L"crash-session.json"), "{\"schema\":1,\"when\":\"2026-11-15 22:31:05\",\"exitCode\":\"0xC0000005\",\"reason\":\"the game ended with an error code\",\"summary\":\"last line: CRASH at game+0x74e4f0 in " + std::string(me.profile.size(), ' ') + "\"}");
    json::Value s = J(report::session(game));
    CHECK(s.str("profile") == "GoTVR" && s.get("crash") && s.get("crash")->boolean("found") && s.get("crash")->boolean("fresh") && s.get("crash")->str("exitCode") == "0xC0000005");
    CHECK(s.get("lines") && s.get("lines")->a.size() == 1 && has(s.get("lines")->a[0].s, "game+0x74e4f0"));
    CHECK(has(s.str("issues"), "github.com/") && has(s.str("issues"), "/issues/new"));
    // The launcher tests share one folder, and gamegfx_test's saves leave real pre-save backups in the test state
    // (settings/history/game-graphics-*.json). Count the fixture's own rows; history rows must be settings rows.
    int present = 0, settingsRows = 0, history = 0, historySettings = 0;
    for (auto &f : s.get("files")->a) {
        if (f.str("name").rfind("settings/history/", 0) == 0) { history += f.boolean("present"); historySettings += f.boolean("settings"); continue; }
        present += f.boolean("present"); settingsRows += f.boolean("settings");
    }
    CHECK(present == 5 && settingsRows == 2);   // GoTVR and Cheeky settings share the player's include-settings choice
    CHECK(history == historySettings);           // a pre-save backup is always under the settings choice

    // 4 the archive: logs redacted, the settings only when asked, report.txt names everything
    {   report::Built b; std::string err; CHECK(report::build(game, "I drew the bow at " + priv + " and it closed.", false, b, err) && err.empty());
        auto z = unzip(b.zip);
        CHECK(z.count("gotvr.log") && z.count("host.log") && z.count("gotvr.prev.log") && z.count("crash-session.json") && z.count("report.txt") && !z.count("settings/gotvr.ini") && !z.count("host.prev.log"));
        for (auto &f : z) { CHECK(!has(f.second, me.profile)); if (me.user.size() >= 2) CHECK(!has(f.second, "\\Us" "ers\\" + me.user + "\\")); }
        CHECK(has(z["gotvr.log"], "%USERPROFILE%\\AppData\\Local\\secret.dll") && has(z["gotvr.log"], "code c0000005"));
        const std::string &r = z["report.txt"];
        CHECK(has(r, "GoTVR problem report") && has(r, "exit code 0xC0000005") && has(r, "game+0x74e4f0") && has(r, "I drew the bow at %USERPROFILE%") && has(r, "gotvr.ini was not included") && has(r, "xinput1_4.dll (the mod): 14 bytes") && has(r, "SHA-256 " + win::sha256("MZ release mod")) && has(r, "Settings folder of the installed mod: GoTVR\r\n"));
        report::Built b2; CHECK(report::build(game, "", true, b2, err)); auto z2 = unzip(b2.zip);
        CHECK(z2.count("settings/gotvr.ini") && has(z2["settings/gotvr.ini"], "xr_runtime_json=%USERPROFILE%\\rt.json") && has(z2["report.txt"], "(nothing)") && !has(z2["report.txt"], "was not included"));
        // the originals are untouched
        std::string ini; win::readFile(win::join(mod, L"gotvr.ini"), ini); CHECK(has(ini, me.profile));
    }
    // 5 create: a .zip where asked, nothing for a cancel or another extension
    {   std::string err, code; const std::wstring out = win::join(root, L"reportgame\\out\\GoTVR-report-test.zip"); win::makeDirs(win::parent(out));
        json::Value r = J(report::create(game, "words", false, out, err, code)); CHECK(code.empty() && r.str("path") == win::utf8(out) && r.get("files") && r.get("files")->a.size() == 10 && !r.boolean("tooBig"));
        std::string onDisk; CHECK(win::readFile(out, onDisk) && unzip(onDisk).count("report.txt"));
        err.clear(); code.clear(); CHECK(report::create(game, "", false, L"", err, code).empty() && code == "cancelled");
        err.clear(); code.clear(); CHECK(report::create(game, "", false, win::join(root, L"reportgame\\out\\x.exe"), err, code).empty() && code == "invalid" && !win::isFile(win::join(root, L"reportgame\\out\\x.exe")));
        CHECK(report::defaultName().size() == wcslen(L"GoTVR-report-20261115-223105.zip"));
    }
    // 6 a log over the limit keeps its start and its end
    {   const std::wstring p = win::join(mod, L"long.log"); std::string big = "HEAD-OF-LOG " + std::string(5000, 'a') + " MIDDLE " + std::string(5000, 'b') + " END-OF-LOG";
        put(p, big); std::string got; bool cut = false; CHECK(report::readCapped(p, got, cut, 4096, 1024) && cut && has(got, "HEAD-OF-LOG") && has(got, "END-OF-LOG") && !has(got, "MIDDLE") && has(got, "left out of the report") && got.size() < 4400);
        std::string all; CHECK(report::readCapped(p, all, cut) && !cut && all == big); CHECK(!report::readCapped(win::join(mod, L"none.log"), all, cut));
        CHECK(report::modSessionLog("gotvr.log") && report::modSessionLog("gotvr.prev.log") && report::modSessionLog("history/gotvr-test.log"));
        CHECK(!report::modSessionLog("history/host-test.log") && !report::modSessionLog("native/game.log"));
        // Split a genuine event across the 256 KiB read boundary; discard
        // non-event lines, including an imitation in unrelated log text.
        std::string events(262137,'x');
        events+="\n[12345] BLADE: gesture accepted\r\n[3] AUDIO: copied [456] BLADE: unrelated\n";
        events+=std::string(9000,'z')+"\n[6] BLADE: queue accepted\n"+std::string(4096,'y');
        put(p,events);got.clear();
        CHECK(report::readCapped(p,got,cut,4096,1024,true) && cut && has(got,"gesture accepted") && has(got,"queue accepted") && !has(got,"unrelated"));
        got.clear();CHECK(report::readCapped(p,got,cut,4096,1024,false) && !has(got,"gesture accepted"));
    }
    // 7 a newer session replaces the logs: the note is still shown, but no longer as this session's
    {   Sleep(1200); put(win::join(mod, L"gotvr.log"), "[1] a new start\r\n");
        report::Crash c = report::crashNote(game); CHECK(c.found && c.fresh);   // within two minutes it still counts (the host writes its note as the game ends)
        report::Built b; std::string err; CHECK(report::build(game, "", false, b, err) && has(unzip(b.zip)["report.txt"], "GoTVRHost's note:")); }
    // 8 a test build: the report is made from GoTVR-vr-test
    {   static const wchar_t marker[] = L"%.*ls\\GoTVR-vr-test"; std::string dll = "MZ "; dll.append((const char *)marker, sizeof marker);
        put(win::join(game, L"xinput1_4.dll"), dll); put(win::join(game, L"GoTVR-vr-test\\gotvr.log"), "[1] the test build's log\r\n"); put(win::join(game, L"GoTVR-vr-test\\GoTVRHost.exe"), "MZ");
        report::Built b; std::string err; CHECK(report::build(game, "", false, b, err)); auto z = unzip(b.zip);
        CHECK(has(z["gotvr.log"], "the test build's log") && !z.count("crash-session.json") && has(z["report.txt"], "GoTVR-vr-test (a test build)") && has(z["report.txt"], "No crash note from GoTVRHost")); }
    // 9 the launcher's own path for GoTVRHost
    {   report::rememberLauncher(L"C:\\Games\\GoTVRLauncher.exe"); std::string t; CHECK(win::readFile(win::join(svc::stateDir(), L"launcher-path.txt"), t) && t == "C:\\Games\\GoTVRLauncher.exe"); }

    // 10 Early-startup report: hardware does not depend on GoTVRHost, and absent
    // fault notes must never be described as evidence of a normal exit.
    {
        const char* rendererFile = "native/Ghost of Tsushima DIRECTOR'S CUT.log";
        put(win::join(report::nativeGameLogDir(), L"Ghost of Tsushima DIRECTOR'S CUT.log"),
            "09:01 (000001) > [Startup] Username: MUST NOT COLLECT [D3D]\r\n"
            "09:02 (000001) > [CRS] Client ID: MUST NOT COLLECT\r\n"
            "09:03 (000001) > [NxApp] Streamline was disabled by the application.\r\n"
            "09:04 (000001) > [D3D] CreateCommandAllocator failed with HRESULT 0x887a0005 " + priv + "\r\n");
        const auto early = win::join(root, L"early-report-game");
        const auto folder = win::join(early, L"GoTVR");
        put(win::join(early, L"xinput1_4.dll"), "MZ normal");
        put(win::join(folder, L"gotvr.log"), "[9] VIEW: head roll rendered\r\n");
        put(win::join(folder, L"gotvr.ini"), "[gotvr]\r\nvr_runtime=steamvr\r\nunknown_key=keep\r\n");
        const auto cheeky = win::join(early, L"CheekyFoveatedDLSS");
        put(win::join(cheeky, L"CheekyFoveatedDLSS.ini"), "[Settings]\r\nEnabled=true\r\n");
        put(win::join(cheeky, L"CheekyFoveatedDLSS-Host.log"), "Initializing standalone host " + priv);
        put(win::join(cheeky, L"CheekyFoveatedDLSS-Standalone.log"), "runtime entry " + priv);
        put(win::join(report::sharedTemp(), L"CheekyFoveatedDLSS_crash.log"), "HOOKDBG EXCEPTION " + priv);
        put(win::join(report::sharedTemp(), L"CheekyOpenXR-42-123.log"), "OpenXR startup " + priv);
        put(win::join(report::sharedTemp(), L"unrelated-private.log"), "MUST NOT COLLECT");
        for (int i = 0; i < 10; ++i)
            put(win::join(folder, L"log-history\\gotvr-session-" + std::to_wstring(i) + L".log"), "old game " + std::to_string(i));
        put(win::join(folder, L"log-history\\host-session-1.log"), "old host session");
        put(win::join(folder,L"log-history\\gotvr-session-9.log"),std::string(600000,'x')+
            "\n[123] BLADE: recognized "+priv+"\n[124] OTHER: missing-middle-private\n"+std::string(4u<<20,'y'));
        put(win::join(folder, L"OFXR\\ofxr-bridge-flight-local.log"), "OFXR local " + priv);
        put(win::join(folder, L"OFXR\\XR_APILAYER_OFXRBridge.json"), "{\"api_layer\":{\"implementation_version\":\"994\",\"library_path\":\"XR_APILAYER_XRFrameBridge_diagnostic.dll\"}}");
        put(win::join(folder, L"OFXR\\ofxr-benchmark-local.benchmark.log"), "OFXR timing");
        put(win::join(folder, L"OFXR\\ofxr-worker-failure-1.txt"), "worker failed");
        put(win::join(report::sharedOfxrLogs(), L"ofxr-bridge-flight-shared.log"), "shared OFXR " + priv);
        const auto bigPath = win::join(cheeky, L"CheekyFoveatedDLSS-large.log");
        const auto large = "BEGIN " + std::string(5u << 20, 'x') + " END";
        put(bigPath, large);
        report::Built b; std::string err; CHECK(report::build(early, "startup crashed", false, b, err));
        auto z = unzip(b.zip);
        CHECK(z.count("system.json") && z.count("report-files.json"));
        CHECK(z.count(rendererFile) && has(z[rendererFile], "0x887a0005") && has(z[rendererFile], "Streamline"));
        CHECK(has(z[rendererFile], "%USERPROFILE%") && !has(z[rendererFile], "MUST NOT COLLECT"));
        auto sys = J(z["system.json"]);
        CHECK(sys.str("windows").find("Windows") != std::string::npos);
        CHECK(sys.get("cpu") && sys.get("memory") && sys.get("graphics") && sys.get("openxr") && sys.get("files"));
        CHECK(sys.get("openxr")->str("selected") == "steamvr");
        CHECK(sys.get("files")->get("host") && !sys.get("files")->get("host")->boolean("present"));
        CHECK(!z.count("settings/gotvr.ini") && !z.count("settings/cheeky.ini"));
        CHECK(z.count("cheeky/CheekyFoveatedDLSS-Host.log") && z.count("cheeky/CheekyFoveatedDLSS-Standalone.log"));
        CHECK(z.count("cheeky/shared/CheekyFoveatedDLSS_crash.log") && z.count("cheeky/shared/CheekyOpenXR-42-123.log"));
        CHECK(z.count("ofxr/ofxr-bridge-flight-local.log") && z.count("ofxr/ofxr-benchmark-local.benchmark.log"));
        CHECK(z.count("ofxr/ofxr-worker-failure-1.txt") && z.count("ofxr/shared/ofxr-bridge-flight-shared.log"));
        CHECK(z.count("components/ofxr-manifest.json") && has(z["components/ofxr-manifest.json"], "994"));
        unsigned history = 0; for (const auto &entry : z) if (entry.first.rfind("history/gotvr-", 0) == 0) ++history;
        CHECK(history == 8 && z.count("history/host-session-1.log"));
        CHECK(z.count("history/gotvr-session-9.log") && !z.count("history/gotvr-session-0.log"));
        const auto &priorBlade=z["history/gotvr-session-9.log"];
        CHECK(has(priorBlade,"[123] BLADE: recognized %USERPROFILE%") && !has(priorBlade,priv) && !has(priorBlade,"missing-middle-private"));
        const auto &truncated = z["cheeky/CheekyFoveatedDLSS-large.log"];
        CHECK(truncated.size() < report::kExtraLog + 200 && has(truncated, "BEGIN") && has(truncated, " END") && has(truncated, "left out of the report"));
        CHECK(has(z["report.txt"], "exit cause is unknown") && !has(z["report.txt"], "game ended normally"));
        CHECK(has(z["report-files.json"], "association unverified") && has(z["report-files.json"], "not found"));
        for (auto &entry : z) { CHECK(!has(entry.second, me.profile) && !has(entry.second, "MUST NOT COLLECT")); }
        std::string unchanged; CHECK(win::readFile(bigPath, unchanged) && unchanged == large);
        CHECK(win::readFile(win::join(folder, L"gotvr.ini"), unchanged) && unchanged == "[gotvr]\r\nvr_runtime=steamvr\r\nunknown_key=keep\r\n");
        report::Built with; CHECK(report::build(early, "", true, with, err)); auto included = unzip(with.zip);
        CHECK(included.count("settings/gotvr.ini") && included.count("settings/cheeky.ini"));
    }

    // 11 Settings-change evidence: copies of pre-save state, native fields even
    // when no launcher control exposes them, opt-in and no modification.
    {
        const auto folder = win::join(root, L"settings-report-game\\GoTVR");
        const auto settingGame = win::parent(folder);
        put(win::join(settingGame, L"xinput1_4.dll"), "MZ normal");
        put(win::join(folder, L"gotvr.ini"), "[gotvr]\r\nxr=4\r\nvr_same_frame=1\r\nvr_afw=0\r\nrender_size=3840\r\n");
        for (int i = 0; i < 10; ++i) {
            const auto name = L"gotvr.ini.launcher-0" + std::to_wstring(i) + L".bak";
            put(win::join(folder, name), "[gotvr]\r\nrender_size=4096\r\nxr_runtime_json=" + priv + "\r\n");
        }
        put(win::join(folder, L"unrelated.bak"), "DO NOT COLLECT UNRELATED BACKUP");
        put(win::join(settingGame, L"GoTVR-vr-test\\gotvr.ini.launcher-99.bak"), "DO NOT COLLECT OTHER PROFILE");
        const auto backup = win::join(svc::stateDir(), L"backups\\game-graphics-fixture.json");
        json::Writer previous; previous.beginObject().kvInt("ShadowQuality", 4).kv("path", me.profile).endObject();
        put(backup, previous.text());
        put(win::join(svc::stateDir(), L"backups\\startup-graphics-fixture.json"), "{\"VSync\":1}");
        HKEY key = nullptr;
        CHECK(RegCreateKeyExW(HKEY_CURRENT_USER, registryKey.c_str(), 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &key, nullptr) == ERROR_SUCCESS);
        DWORD shadow = 1, cap = 60;
        if (key) {
            CHECK(RegSetValueExW(key, L"ShadowQuality", 0, REG_DWORD, (BYTE *)&shadow, sizeof shadow) == ERROR_SUCCESS);
            CHECK(RegSetValueExW(key, L"UnexposedFrameCapFixture", 0, REG_DWORD, (BYTE *)&cap, sizeof cap) == ERROR_SUCCESS);
            const wchar_t secret[] = L"NOT A GRAPHICS DWORD";
            CHECK(RegSetValueExW(key, L"IgnoreStringFixture", 0, REG_SZ, (const BYTE *)secret, sizeof secret) == ERROR_SUCCESS);
            RegCloseKey(key);
        }
        const auto before = report::graphicsSnapshot();
        const auto backupHash = win::sha256File(backup), iniHash = win::sha256File(win::join(folder, L"gotvr.ini"));
        report::Built b; std::string err; CHECK(report::build(settingGame, "any option triggers it", true, b, err));
        const auto z = unzip(b.zip);
        const auto native = J(z.at("settings/game-graphics.json"));
        CHECK(native.boolean("exists") && native.boolean("enumerationComplete"));
        CHECK(native.get("values") && native.get("values")->get("ShadowQuality") && native.get("values")->get("ShadowQuality")->n == 1);
        CHECK(native.get("values")->get("UnexposedFrameCapFixture") && native.get("values")->get("UnexposedFrameCapFixture")->n == 60);
        CHECK(!native.get("values")->get("IgnoreStringFixture"));
        unsigned count = 0; for (const auto &entry : z) {
            if (entry.first.rfind("settings/history/gotvr.ini.launcher-", 0) == 0) ++count;
            CHECK(!has(entry.second, "DO NOT COLLECT") && !has(entry.second, me.profile));
        }
        CHECK(count == 8);
        CHECK(z.count("settings/history/game-graphics-fixture.json") && z.count("settings/history/startup-graphics-fixture.json"));
        CHECK(has(z.at("report-files.json"), "not proof the save/launch completed"));
        CHECK(before == report::graphicsSnapshot());
        CHECK(backupHash == win::sha256File(backup) && iniHash == win::sha256File(win::join(folder, L"gotvr.ini")));
        report::Built excluded; CHECK(report::build(settingGame, "", false, excluded, err));
        for (const auto &entry : unzip(excluded.zip)) CHECK(entry.first.rfind("settings/", 0) != 0);
        CHECK(RegDeleteTreeW(HKEY_CURRENT_USER, registryRoot.c_str()) == ERROR_SUCCESS);
    }
    // 0.22.282 the automatic eye pictures: whole, byte for byte (never redacted - pixel bytes are not text), at most the newest 4, under pictures/
    {   std::string pic("BM", 2); for (int i = 0; i < (int)(1800u << 10); ++i) pic.push_back((char)(i * 131 + (i >> 9)));
        pic += me.user + "\r\n" + std::string(3, '\0');   // a user-name byte run inside the pixels must survive
        // Case 8 installed the isolated profile in this fake game directory.
        const std::wstring fl = win::join(svc::modDir(game), L"flash");
        put(win::join(fl, L"auto-mod-L-engineframe100.bmp"), pic); put(win::join(fl, L"auto-mod-R-engineframe100.bmp"), pic);
        put(win::join(fl, L"auto-host-L-frame7-pairwarp.bmp"), pic); put(win::join(fl, L"auto-host-R-frame7-copy.bmp"), pic);
        put(win::join(fl, L"full01-L-engineframe9.bmp"), pic);   // a fullpic research picture: not collected
        report::Built b; std::string err; CHECK(report::build(game, "", false, b, err)); auto z = unzip(b.zip);
        CHECK(z.count("pictures/auto-mod-L-engineframe100.bmp") && z.count("pictures/auto-mod-R-engineframe100.bmp") && z.count("pictures/auto-host-L-frame7-pairwarp.bmp") && z.count("pictures/auto-host-R-frame7-copy.bmp"));
        CHECK(!z.count("pictures/full01-L-engineframe9.bmp"));
        CHECK(z["pictures/auto-mod-L-engineframe100.bmp"] == pic && z["pictures/auto-host-R-frame7-copy.bmp"] == pic);
        CHECK(has(z["report-files.json"], "full-resolution centre crop"));
        Sleep(1200); put(win::join(fl, L"auto-mod-L-engineframe200.bmp"), pic);   // a newer session's picture: still at most 4
        report::Built b2; CHECK(report::build(game, "", false, b2, err)); auto z2 = unzip(b2.zip); unsigned n = 0; for (auto &e : z2) n += e.first.rfind("pictures/", 0) == 0;
        CHECK(n == 4 && z2.count("pictures/auto-mod-L-engineframe200.bmp"));
        put(win::join(fl, L"auto-hud-1-0ms.bmp"), pic); put(win::join(fl, L"auto-hud-2-2000ms.bmp"), pic); put(win::join(fl, L"auto-hud-3-5000ms.bmp"), pic);   // 27 Nov: the HUD pictures have their own 3 slots
        report::Built b3; CHECK(report::build(game, "", false, b3, err)); auto z3 = unzip(b3.zip); unsigned m = 0, h = 0; for (auto &e : z3) { m += e.first.rfind("pictures/auto-", 0) == 0; h += e.first.rfind("pictures/auto-hud-", 0) == 0; }
        CHECK(h == 3 && m == 7 && z3["pictures/auto-hud-3-5000ms.bmp"] == pic && has(z3["report-files.json"], "the whole HUD image")); }
    // Incident matching uses the native time and corroborating game thread, not the time the ZIP is created.
    {
        using namespace report_incident;
        const auto scene=win::join(root,L"report-gpu-incident"), moddir=win::join(scene,L"GoTVR");
        put(win::join(scene,L"xinput1_4.dll"),"MZ normal");
        const std::string trace="[520] pid=31028 exe=GhostOfTsushima.exe config: xr=4\n"
            "[580] GPU BOOT: only observed device removed (factory identity unconfirmed) before native GPU confirmation; renderer hooks stayed inactive\n"
            "[720] CRASH (first chance - the game may still handle it): code c0000005 thread 31352 at game+0x43c120\n";
        auto native=win::join(report::nativeGameLogDir(),L"Ghost of Tsushima DIRECTOR'S CUT.log"),glog=win::join(moddir,L"gotvr.log");
        put(glog,trace);FILETIME ft{};GetSystemTimeAsFileTime(&ft);Time incidentTime=ticks(ft);SYSTEMTIME u{},l{};
        FileTimeToSystemTime(&ft,&u);SystemTimeToTzSpecificLocalTime(nullptr,&u,&l);
        char time[42];snprintf(time,sizeof time,"%02u:%02u:%02u:%03u (00031352) > ",l.wHour,l.wMinute,l.wSecond,l.wMilliseconds);
        const auto prefix=std::string(time);
        const auto localPrefix=[&](Time at,DWORD tid){
            FILETIME t=filetime(at);SYSTEMTIME u{},l{};FileTimeToSystemTime(&t,&u);SystemTimeToTzSpecificLocalTime(nullptr,&u,&l);
            char stamp[48];snprintf(stamp,sizeof stamp,"%02u:%02u:%02u:%03u (%08lu) > ",l.wHour,l.wMinute,l.wSecond,l.wMilliseconds,tid);
            return std::string(stamp);
        };
        const std::string alloc="[D3D] device->CreateCommandAllocator(...) failed with HRESULT 2289696773 (0x887a0005)\n";
        const auto prior=localPrefix(incidentTime-10000,31352);
        const auto foreign=localPrefix(incidentTime,7600);
        const auto lines=prior+"[Startup] Build: v1053\n"+prior+alloc+
            prefix+"[Render] Querying GPU temperature\n"+
            prefix+"[D3D] ERROR! Device removed detected (0x887A0001: DXGI_ERROR_INVALID_CALL)\n";
        put(native,lines);
        const auto local=win::join(root,L"report-incident-fixture");
        const auto wer=win::join(local,L"Microsoft\\Windows\\WER\\ReportArchive");
        auto reportText=[&](Time t,const char* app){return std::string("EventType=APPCRASH\r\nNsAppName=")+app+"\r\nEventTime="+std::to_string(t)+
            "\r\nSig[0].Value="+app+"\r\nSig[3].Name=Fault Module Name\r\nSig[3].Value=d3d12core.dll\r\nSig[6].Name=Exception Code\r\nSig[6].Value=c0000005\r\nUserComment=PRIVATE CANARY\r\n";};
        put(win::join(wer,L"AppCrash_GhostOfTsushima.good\\Report.wer"),reportText(incidentTime,"GhostOfTsushima.exe"));
        put(win::join(wer,L"AppCrash_GhostOfTsushima.stale\\Report.wer"),reportText(incidentTime-86400*second,"GhostOfTsushima.exe"));
        put(win::join(wer,L"AppCrash_GhostOfTsushima.else\\Report.wer"),reportText(incidentTime,"Another.exe"));
        put(win::join(local,L"CrashDumps\\GhostOfTsushima.exe.31028.dmp"),"PRIVATE CANARY GAME MEMORY");
        put(win::join(local,L"CrashDumps\\GhostOfTsushima.exe.88.dmp"),"PRIVATE CANARY WRONG PROCESS");
        const auto userCache=win::join(local,L"Roaming\\Sucker Punch Productions\\Ghost of Tsushima DIRECTOR'S CUT\\user.pso");
        std::string cache(12+2*204,'\0');auto word=[&](size_t at,unsigned value){memcpy(cache.data()+at,&value,4);};
        word(0,2);word(4,6);word(8,0xdecafbad);
        for(size_t pos:{12u,216u}){word(pos+4,unsigned(pos));cache[pos+27]=123;unsigned h=0;
            for(size_t k=4;k<204;k++)h=h*0x3e5u+static_cast<unsigned char>(cache[pos+k]);word(pos,h);}
        put(userCache,cache);put(win::join(scene,L"default.pso"),"PRIVATE CANARY STOCK CACHE");
        report::Built built;std::string err;CHECK(report::build(scene,"",false,built,err));const auto files=unzip(built.zip);
        const auto text=files.at("gpu-incident.json");const auto incident=J(text);
        CHECK(files.count("gpu-dump-evidence.json")&&J(files.at("gpu-dump-evidence.json")).get("records"));
        CHECK(incident.str("deviceReason")=="0x887A0001"&&incident.str("apiReportingFailure")=="CreateCommandAllocator");
        CHECK(incident.str("nativeApiHresult")=="0x887A0005"&&incident.str("nativeApiFailureUtc")==utc(incidentTime-10000));
        CHECK(incident.get("gamePid")&&incident.get("gamePid")->n==31028&&incident.get("nativeThreadId")->n==31352);
        CHECK(has(incident.str("phase"),"VR renderer hooks deferred"));
        CHECK(incident.get("archivedWindowsErrorReports")&&incident.get("archivedWindowsErrorReports")->a.size()==1);
        CHECK(incident.get("gameDumpMetadata")&&incident.get("gameDumpMetadata")->a.size()==1);
        CHECK(has(text,"d3d12core.dll")&&!has(text,"PRIVATE CANARY")&&!has(text,"Another.exe")&&!has(text,"31028.dmp"));
        CHECK(identify(lines,incidentTime,trace,incidentTime+600*second).pid==0);
        std::string different=trace;different.replace(different.find("31352"),5,"31351");
        CHECK(identify(lines,incidentTime,different,incidentTime).pid==0);
        CHECK(!identify(lines,incidentTime+600*second,trace,incidentTime).time);
        const auto removal=prefix+"[D3D] ERROR! Device removed detected (0x887A0001: DXGI_ERROR_INVALID_CALL)\n";
        const std::string worker="[Render] CreateComputePipelineState failed.\n";
        const std::string workerHr="[D3D] hr failed with HRESULT 2289696773 (0x887a0005)\n";
        CHECK(identify(prior+worker+foreign+alloc+prior+workerHr+removal,incidentTime,"",0).api=="CreateComputePipelineState");
        CHECK(identify(foreign+worker+prior+workerHr+removal,incidentTime,"",0).api.empty());
        CHECK(identify(prior+worker+prior+"[Render] Other operation\n"+prior+workerHr+removal,incidentTime,"",0).api.empty());
        CHECK(identify(localPrefix(incidentTime-3*second,31352)+alloc+removal,incidentTime,"",0).api.empty());
        CHECK(identify(prior+alloc+prior+"[Startup] Build: new session\n"+removal,incidentTime,"",0).api.empty());
        CHECK(identify(prior+"[D3D] device->Present(...) failed with HRESULT 0x80070057\n"+removal,incidentTime,"",0).api.empty());
        auto e=identify(lines,incidentTime,trace,incidentTime);
        json::Writer matched;matched.beginArray();
        std::wstring xml=L"<Event><System><EventID>1000</EventID><TimeCreated SystemTime='2026-12-05T23:40:35.426Z'/></System><EventData><Data Name='AppName'>GhostOfTsushima.exe</Data><Data Name='ProcessId'>0x7934</Data></EventData></Event>";
        CHECK(addEvent(matched,xml,"Application Error",e));
        e.pid=42;CHECK(!addEvent(matched,xml,"Application Error",e));matched.endArray();
        SourceStatus pr{L"Application",L"Application Error"};CHECK(std::string(pr.state())=="no_matching_events");
        pr.error=ERROR_ACCESS_DENIED;CHECK(std::string(pr.state())=="access_denied");
        pr.error=ERROR_EVT_CHANNEL_NOT_FOUND;CHECK(std::string(pr.state())=="not_present");
        pr.error=0;pr.disabled=true;CHECK(std::string(pr.state())=="disabled");pr.disabled=false;
        pr.limited=true;CHECK(std::string(pr.state())=="bounded");pr.limited=false;pr.retained=1;CHECK(std::string(pr.state())=="matching_events");
        json::Writer gfx;gfx.beginArray();
        const std::wstring gx=L"<Event><EventID>540</EventID><TimeCreated SystemTime='2026-12-05T23:40:35.426Z'/><Data Name='EngineOrdinal'>0</Data><Data Name='LastHwSubmittedFenceId'>0x1234</Data><Data Name='Reason'>PRIVATE CANARY</Data><Data Name='Secret'>private</Data></Event>";
        CHECK(addEvent(gfx,gx,"Microsoft-Windows-DxgKrnl",e));gfx.endArray();
        CHECK(has(gfx.text(),"LastHwSubmittedFenceId")&&has(gfx.text(),"\"EngineOrdinal\":\"0\"")&&!has(gfx.text(),"CANARY")&&!has(gfx.text(),"Secret"));
        json::Writer d3;d3.beginArray();
        const std::wstring hr=L"<Event><EventID>95</EventID><Execution ThreadID='11' ProcessID='42'/><TimeCreated SystemTime='2026-12-05T23:40:35.426Z'/><Data Name='m_hr'>-2005270523</Data></Event>";
        CHECK(addEvent(d3,hr,"Microsoft-Windows-Direct3D12",e));
        e.pid=43;CHECK(!addEvent(d3,hr,"Microsoft-Windows-Direct3D12",e));
        d3.endArray();CHECK(has(d3.text(),"0x887A0005")&&has(d3.text(),"in game PID"));
        CHECK(failedHresult(L"0").empty()&&failedHresult(L"0x887a0001")=="0x887A0001"&&failedHresult(L"PRIVATE").empty());
        const auto tracePath=win::join(moddir,L"gpu-startup-trace.json"),faultPath=win::join(moddir,L"gpu-first-fault.log");
        const Time processStart=incidentTime-12*second;
        const auto traceBody=[&](DWORD pid,Time start,Time finish){
            json::Writer z;z.beginObject().kvInt("schema",1).kvInt("gamePid",pid).kv("processStartFiletime",std::to_string(start))
             .kv("captureStartFiletime",std::to_string(finish-14*second)).kv("capturedThroughFiletime",std::to_string(finish))
             .kv("session","access denied").kv("phase","game process not observed").endObject();return std::string(z.text());
        };
        auto faultHeader=[&](DWORD pid){return std::string("GOTVR_GPU_FIRST_FAULT v1 pid=")+std::to_string(pid)+" utc_filetime="+
             std::to_string(incidentTime)+" tick_ms=123 gameStartFiletime="+std::to_string(processStart)+"\n device lost";};
        put(faultPath,faultHeader(31028));put(tracePath,traceBody(31028,processStart,incidentTime));
        report::Built joined;CHECK(report::build(scene,"",false,joined,err));const auto jf=unzip(joined.zip);
        CHECK(jf.count("gpu-first-fault.log")&&jf.count("gpu-startup-trace.json")&&has(jf.at("launch-fault-evidence.json"),"exact game PID and creation time"));
        const auto collect=[&]{return report_launch_fault::collect(moddir,identify(lines,incidentTime,trace,incidentTime),trace,incidentTime,incidentTime,incidentTime);};
        put(tracePath,traceBody(31028,processStart-second,incidentTime));CHECK(collect().trace.body.empty());
        put(tracePath,traceBody(31028,processStart,incidentTime));
        auto flat=report_launch_fault::collect(moddir,{},"",0,0,incidentTime);
        CHECK(flat.faultTime==incidentTime&&flat.faultPid==31028&&!flat.trace.body.empty()&&!flat.fault.body.empty());
        put(tracePath,traceBody(31027,processStart,incidentTime));
        auto otherProcess=collect();CHECK(otherProcess.trace.status=="different_process"&&otherProcess.trace.body.empty()&&has(otherProcess.index,"access denied"));
        put(tracePath,traceBody(0,0,incidentTime));auto denied=collect();CHECK(!denied.trace.body.empty()&&has(denied.trace.association,"unverified"));
        put(tracePath,traceBody(31028,processStart-600*second,incidentTime-600*second));CHECK(collect().trace.body.empty());
        put(faultPath,faultHeader(7777));CHECK(collect().fault.status=="different_incident");
        put(tracePath,std::string(384*1024+1,'x'));CHECK(collect().trace.status=="above_size_bound");
        const auto cacheJson=J(files.at("pipeline-caches.json"));const auto* user=cacheJson.get("user");const auto* stock=cacheJson.get("stock");
        CHECK(user&&user->str("sha256")==win::sha256(cache)&&user->get("rows")&&user->get("rows")->a.size()==2);
        CHECK(stock&&stock->str("sha256")==win::sha256("PRIVATE CANARY STOCK CACHE")&&!stock->get("rows"));
        CHECK(!has(files.at("pipeline-caches.json"),"PRIVATE CANARY")&&!files.count("default.pso")&&!files.count("user.pso"));
        cache.back()=1;put(userCache,cache);json::Writer bad;pipelineCache(bad,userCache,true);CHECK(J(bad.text()).boolean("rowsOmitted")&&!has(bad.text(),"nativeChecksum"));
        put(userCache,"wrong header");json::Writer unknown;pipelineCache(unknown,userCache,true);CHECK(!has(unknown.text(),"nativeChecksum"));
    }
    printf(fails ? "%d FAILED\n" : "all report tests passed\n", fails);
    return fails != 0;
}
