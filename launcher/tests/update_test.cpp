// The launcher's own update: the release description is read strictly, and replacing a file in use keeps or restores the old one.
// Works on temporary files beside the test exe only - no network, nothing of the real launcher.
#include "../src/update.h"
#include <cstdio>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static void put(const std::wstring &p, const std::string &d) { win::makeDirs(win::parent(p)); win::writeFileAtomic(p, d); }
static std::string get(const std::wstring &p) { std::string d; win::readFile(p, d); return d; }

int wmain() {
    const std::string sha(64, 'a');
    auto text = [&](const std::string &tag, const std::string &digest, const std::string &size, const std::string &asset) {
        return "{\"schema\":1,\"tag\":\"" + tag + "\",\"commit\":\"0123456789abcdef0123456789abcdef01234567\",\"published\":\"2026-11-15T00:00:00Z\",\"title\":\"A title\",\"asset\":\"" + asset + "\",\"size\":" + size + ",\"sha256\":\"" + digest + "\"}";
    };
    update::Manifest m; std::string e;
    CHECK(update::parseManifest(text("build-12", sha, "8274432", "GoTVRLauncher.exe"), m, e));
    CHECK(m.tag == "build-12" && m.size == 8274432 && m.sha256 == sha && m.commit.size() == 40 && m.title == "A title");
    CHECK(update::parseManifest(text("v0.22.236_1", std::string(64, 'A'), "5000", "GoTVRLauncher.exe"), m, e) && m.sha256 == sha);   // upper-case digest accepted, compared lower-case
    // refused: a tag that would change the download address, a short digest, a wrong asset, sizes out of range, not JSON
    for (const char *bad : {"../x", "a/b", "a b", "", "-x", ".x", "a..b", "a%2f", "a?b"}) CHECK(!update::parseManifest(text(bad, sha, "5000", "GoTVRLauncher.exe"), m, e));
    CHECK(!update::parseManifest(text("build-1", sha.substr(1), "5000", "GoTVRLauncher.exe"), m, e));
    CHECK(!update::parseManifest(text("build-1", std::string(64, 'g'), "5000", "GoTVRLauncher.exe"), m, e));
    CHECK(!update::parseManifest(text("build-1", sha, "5000", "Other.exe"), m, e));
    CHECK(!update::parseManifest(text("build-1", sha, "12", "GoTVRLauncher.exe"), m, e));
    CHECK(!update::parseManifest(text("build-1", sha, "999999999999", "GoTVRLauncher.exe"), m, e));
    CHECK(!update::parseManifest("<html>Not Found</html>", m, e) && !e.empty());
    CHECK(!update::parseManifest("[]", m, e));

    // swap: the target is held open the way a running exe is (it can be renamed, not written)
    const std::wstring dir = win::join(win::exeDir(), L"update-swap"), target = win::join(dir, L"GoTVRLauncher.exe"), fresh = win::join(dir, L"new.bin");
    bundle::removeTree(dir);
    put(target, "MZ old launcher"); put(fresh, "MZ new launcher");
    HANDLE held = CreateFileW(target.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(held != INVALID_HANDLE_VALUE);
    e.clear();
    CHECK(update::swapIn(target, fresh, win::sha256("MZ new launcher"), e)); if (!e.empty()) printf("  swap error: %s\n", e.c_str());
    CHECK(get(target) == "MZ new launcher");
    CHECK(get(target + L".old") == "MZ old launcher");
    CloseHandle(held);
    // a second update over the first: the earlier ".old" goes, the newer file comes in
    put(fresh, "MZ newer launcher"); e.clear();
    CHECK(update::swapIn(target, fresh, win::sha256("MZ newer launcher"), e));
    CHECK(get(target) == "MZ newer launcher" && get(target + L".old") == "MZ new launcher");
    // a new file that is not what the release named: the previous launcher is put back, nothing else left behind
    put(fresh, "MZ damaged"); e.clear();
    CHECK(!update::swapIn(target, fresh, win::sha256("MZ something else"), e) && !e.empty());
    CHECK(get(target) == "MZ newer launcher");
    CHECK(!win::isFile(target + L".old"));
    // the new file missing altogether: the same
    DeleteFileW(fresh.c_str()); e.clear();
    CHECK(!update::swapIn(target, fresh, sha, e));
    CHECK(get(target) == "MZ newer launcher" && !win::isFile(target + L".old"));
    bundle::removeTree(dir);

    CHECK(!update::singleFile());   // a test exe has no embedded package
    CHECK(update::selfSha().size() == 64);
    printf(fails ? "update_test: %d FAILED\n" : "update_test: all passed\n", fails);
    return fails ? 1 : 0;
}
