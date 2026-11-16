// Native service tests (Windows exe; run under Wine or Windows) against a fake game folder - never the real one.
#include "../src/services.h"
#include <cstdio>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static void put(const std::wstring &p, const std::string &d) { win::makeDirs(win::parent(p)); win::writeFileAtomic(p, d); }
static std::string get(const std::wstring &p) { std::string d; win::readFile(p, d); return d; }
static json::Value J(const std::string &t) { json::Value v; if (!json::parse(t, v)) printf("bad json: %s\n", t.c_str()); return v; }

int wmain(int argc, wchar_t **argv) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    std::wstring root = win::exeDir();
    std::wstring game = win::join(root, L"fakegame\\Ghost of Tsushima DIRECTOR'S CUT");
    std::wstring liveCopy = argc > 1 ? argv[1] : L"";
    put(win::join(game, L"GhostOfTsushima.exe"), "MZ fake");
    // payload beside the test exe (as in the launcher package)
    put(win::join(root, L"payload\\xinput1_4.dll"), "dll v1");
    put(win::join(root, L"payload\\GoTVR\\GoTVRHost.exe"), "host v1");
    put(win::join(root, L"payload\\GoTVR\\openxr_loader.dll"), "loader");
    put(win::join(root, L"payload\\GoTVR\\fonts\\a.ttf"), "font");
    put(win::join(root, L"payload\\GoTVR\\gotvr.ini"), "[gotvr]\r\nxr=0\r\n"); // must be ignored
    std::string owner = get(win::join(root, L"ui\\launcher\\defaults\\owner-defaults.ini"));
    CHECK(win::sha256(owner) == svc::kOwnerDefaultsSha);

    // 1 validation
    CHECK(J(svc::validateJson(win::join(root, L"fakegame"))).boolean("valid")); // parent folder accepted -> child
    CHECK(J(svc::validateJson(win::join(root, L"fakegame"))).str("dir") == win::utf8(game));
    CHECK(!J(svc::validateJson(root)).boolean("valid"));
    CHECK(!svc::modInstalled(game));
    CHECK(svc::payloadFiles().size() == 4);

    // 2 fresh install: payload copied, owner INI written byte-identical
    svc::Error err;
    std::string r = svc::install(game, err);
    CHECK(err.code.empty()); if (!err.code.empty()) printf("  install error: %s\n", err.message.c_str());
    json::Value iv = J(r);
    CHECK(iv.str("ini") == "created");
    CHECK(get(svc::iniPath(game)) == owner);
    CHECK(get(win::join(game, L"xinput1_4.dll")) == "dll v1");
    CHECK(get(win::join(game, L"GoTVR\\fonts\\a.ttf")) == "font");
    CHECK(svc::modInstalled(game));
    CHECK(win::wide(svc::savedGameDir().empty() ? "" : win::utf8(svc::savedGameDir())) == game);

    // 3 the owner's live INI (copy) is never touched by a reinstall; replaced binaries are backed up
    if (!liveCopy.empty()) put(svc::iniPath(game), get(liveCopy));
    std::string before = get(svc::iniPath(game));
    CHECK(svc::matchesPackage(game));   // the game folder holds this package's mod files
    put(win::join(root, L"payload\\xinput1_4.dll"), "dll v2");
    CHECK(!svc::matchesPackage(game));  // a newer launcher: its mod is offered (Setup, the notice on every page)
    CHECK(J(svc::inspectDir(game)).get("installation")->boolean("modInstalled") && !J(svc::inspectDir(game)).get("installation")->boolean("matchesPackage"));
    err = {}; r = svc::install(game, err);
    CHECK(err.code.empty());
    iv = J(r);
    CHECK(iv.str("ini") == "kept");
    CHECK(get(svc::iniPath(game)) == before);
    CHECK(get(win::join(game, L"xinput1_4.dll")) == "dll v2");
    CHECK(svc::matchesPackage(game));
    std::wstring bdir = win::wide(iv.str("backupDir"));
    CHECK(!bdir.empty() && get(win::join(bdir, L"xinput1_4.dll")) == "dll v1");
    CHECK(!win::isFile(win::join(bdir, L"GoTVR\\GoTVRHost.exe"))); // unchanged files are not rewritten or backed up

    // 4 read: live values, revision
    json::Value c = J(svc::configJson(game));
    CHECK(c.boolean("exists"));
    std::string rev = c.str("revision");
    CHECK(rev == win::sha256(before));
    const json::Value *vals = c.get("values");
    CHECK(vals && vals->get("render_size"));
    std::string oldSize = vals->str("render_size");
    // reading changes nothing
    CHECK(get(svc::iniPath(game)) == before);

    // 5 save one key -> only that key changes, backup kept, new revision
    json::Value patch = J(std::string("{\"render_size\":\"") + (oldSize == "2304" ? "2560" : "2304") + "\"}");
    err = {}; r = svc::saveConfig(game, patch, rev, err);
    CHECK(err.code.empty()); if (!err.code.empty()) printf("  save error: %s\n", err.message.c_str());
    std::string after = get(svc::iniPath(game));
    ini::Section a = ini::read(after), b = ini::read(before);
    int diffs = 0; for (auto &k : b.order) if (a.keys[k][0].value != b.keys[k][0].value) ++diffs;
    CHECK(diffs == 1);
    CHECK(after.size() == before.size());
    // a stale revision (external edit) is rejected and nothing is written
    err = {}; svc::saveConfig(game, J("{\"render_size\":\"2048\"}"), rev, err);
    CHECK(err.code == "changed");
    CHECK(get(svc::iniPath(game)) == after);
    // duplicates are rejected
    put(svc::iniPath(game), "[gotvr]\r\nxr=4\r\nxr=2\r\n");
    std::string drev = win::sha256(get(svc::iniPath(game)));
    err = {}; svc::saveConfig(game, J("{\"xr\":\"1\"}"), drev, err);
    CHECK(err.code == "duplicate");
    CHECK(get(svc::iniPath(game)) == "[gotvr]\r\nxr=4\r\nxr=2\r\n");
    // invalid value rejected
    err = {}; svc::saveConfig(game, J("{\"vr_afw\":\"1\\r\\nxr=9\"}"), drev, err);
    CHECK(err.code == "invalid");

    // 6 inspect finds the saved folder with the mod installed
    json::Value in = J(svc::inspect());
    const json::Value *inst = in.get("installation");
    CHECK(inst && inst->type == json::Value::Object && inst->boolean("modInstalled"));
    CHECK(in.get("payload") && in.get("payload")->boolean("complete"));

    printf(fails ? "%d FAILED\n" : "all service tests passed\n", fails);
    return fails != 0;
}
