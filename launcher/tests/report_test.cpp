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
    int present = 0, settingsRows = 0; for (auto &f : s.get("files")->a) { present += f.boolean("present"); settingsRows += f.boolean("settings"); }
    CHECK(present == 5 && settingsRows == 1);   // two logs, one earlier log, the note, gotvr.ini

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
        json::Value r = J(report::create(game, "words", false, out, err, code)); CHECK(code.empty() && r.str("path") == win::utf8(out) && r.get("files") && r.get("files")->a.size() == 5 && !r.boolean("tooBig"));
        std::string onDisk; CHECK(win::readFile(out, onDisk) && unzip(onDisk).count("report.txt"));
        err.clear(); code.clear(); CHECK(report::create(game, "", false, L"", err, code).empty() && code == "cancelled");
        err.clear(); code.clear(); CHECK(report::create(game, "", false, win::join(root, L"reportgame\\out\\x.exe"), err, code).empty() && code == "invalid" && !win::isFile(win::join(root, L"reportgame\\out\\x.exe")));
        CHECK(report::defaultName().size() == wcslen(L"GoTVR-report-20261115-223105.zip"));
    }
    // 6 a log over the limit keeps its start and its end
    {   const std::wstring p = win::join(mod, L"long.log"); std::string big = "HEAD-OF-LOG " + std::string(5000, 'a') + " MIDDLE " + std::string(5000, 'b') + " END-OF-LOG";
        put(p, big); std::string got; bool cut = false; CHECK(report::readCapped(p, got, cut, 4096, 1024) && cut && has(got, "HEAD-OF-LOG") && has(got, "END-OF-LOG") && !has(got, "MIDDLE") && has(got, "left out of the report") && got.size() < 4400);
        std::string all; CHECK(report::readCapped(p, all, cut) && !cut && all == big); CHECK(!report::readCapped(win::join(mod, L"none.log"), all, cut));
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

    printf(fails ? "%d FAILED\n" : "all report tests passed\n", fails);
    return fails != 0;
}
