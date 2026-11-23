// The launcher's own updates. Every push to the repository's main branch publishes a release (.github/workflows/release.yml) with two
// assets: GoTVRLauncher.exe (the single-file launcher: UI, mod and Cheeky patch inside) and latest.json, which names that file's size and
// SHA-256. The launcher reads latest.json of the newest release, compares the SHA-256 with its own file, and on request downloads the
// new exe, checks it against the manifest, puts it in its own place and starts it. The mod in the game folder is not touched here:
// the new launcher's Setup offers its mod files as before.
// Only GitHub hosts are contacted (net.h), over HTTPS; nothing is sent but the request itself.
#pragma once
#include "services.h"
#include "net.h"
#include "bundle.h"
#include "update_order.h"
#include <functional>

#ifndef GOTVR_RELEASE_TAG
#define GOTVR_RELEASE_TAG ""      // set by tools/build_launcher.py --release-tag for a published build
#endif
#ifndef GOTVR_RELEASE_COMMIT
#define GOTVR_RELEASE_COMMIT ""
#endif

namespace update {

constexpr char kRepo[] = "YouBungy/GhostofTsushimaVR";
constexpr char kAsset[] = "GoTVRLauncher.exe";
constexpr char kManifest[] = "latest.json";
constexpr unsigned long long kMaxExe = 256ull << 20;

struct Manifest { std::string tag, commit, published, title, sha256; unsigned long long size = 0; };

inline bool hexDigest(const std::string &s) {
    if (s.size() != 64) return false;
    for (char c : s) if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
// A tag becomes part of a download address, so only plain characters are accepted.
inline bool plainTag(const std::string &s) {
    if (s.empty() || s.size() > 64 || s[0] == '.' || s[0] == '-') return false;
    for (char c : s) if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '_')) return false;
    return s.find("..") == std::string::npos;
}

inline bool parseManifest(const std::string &text, Manifest &m, std::string &err) {
    json::Value v;
    if (!json::parse(text, v) || v.type != json::Value::Object) { err = "The release description on GitHub could not be read."; return false; }
    m.tag = v.str("tag"); m.commit = v.str("commit"); m.published = v.str("published"); m.title = v.str("title"); m.sha256 = v.str("sha256");
    for (auto &c : m.sha256) if (c >= 'A' && c <= 'F') c = (char)(c - 'A' + 'a');
    const json::Value *sz = v.get("size");
    m.size = sz && sz->type == json::Value::Number && sz->n > 0 ? (unsigned long long)sz->n : 0;
    if (v.str("asset") != kAsset || !plainTag(m.tag) || !hexDigest(m.sha256) || m.size < 4096 || m.size > kMaxExe) { err = "The release description on GitHub is incomplete."; return false; }
    if (m.title.size() > 200) m.title.resize(200);
    if (m.commit.size() > 40) m.commit.resize(40);
    return true;
}

inline std::wstring exePath() { wchar_t b[MAX_PATH * 2]; DWORD n = GetModuleFileNameW(nullptr, b, MAX_PATH * 2); return std::wstring(b, n); }
inline const std::string &selfSha() { static const std::string s = win::sha256File(exePath()); return s; }
// When this launcher was built: the time its linker wrote into the exe; the compile time when that is absent.
inline long long builtAt() {
    const BYTE *base = (const BYTE *)GetModuleHandleW(nullptr);
    if (base) {
        const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
        if (dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0 && dos->e_lfanew < 0x1000) {
            const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
            const DWORD t = nt->Signature == IMAGE_NT_SIGNATURE ? nt->FileHeader.TimeDateStamp : 0;
            if (t > 1735689600u && t < 4102444800u) return (long long)t;   // 2025 .. 2100: a real time, not a reproducible-build marker
        }
    }
    return compileEpoch(__DATE__ " " __TIME__);
}
inline bool olderThanThis(const Manifest &m) { return olderRelease(GOTVR_RELEASE_TAG, m.tag, builtAt(), m.published); }
inline bool singleFile() { return !win::resDirOverride().empty(); }   // only the one-file launcher can replace itself
inline std::string page() { return std::string("https://github.com/") + kRepo + "/releases"; }

inline bool fetchManifest(Manifest &m, std::string &err) {
    net::Result r = net::get(win::wide(std::string("https://github.com/") + kRepo + "/releases/latest/download/" + kManifest), L"", 1u << 20);
    if (!r.ok) { err = r.status == 404 ? "No GoTVR release has been published on GitHub yet." : r.error; return false; }
    return parseManifest(r.body, m, err);
}

// {current:{tag,commit,sha256,singleFile}, latest:{tag,commit,published,title,size,sha256}, updateAvailable, canUpdate, releaseOlder, page}
// releaseOlder: the newest release on GitHub is older than this launcher - it is never offered (update_order.h).
inline std::string check(std::string &err) {
    Manifest m;
    if (!fetchManifest(m, err)) return "";
    const bool other = !selfSha().empty() && selfSha() != m.sha256, older = other && olderThanThis(m), differs = other && !older;
    json::Writer w; w.beginObject();
    w.key("current").beginObject().kv("tag", GOTVR_RELEASE_TAG).kv("commit", GOTVR_RELEASE_COMMIT).kv("sha256", selfSha()).kv("singleFile", singleFile()).endObject();
    w.key("latest").beginObject().kv("tag", m.tag).kv("commit", m.commit).kv("published", m.published).kv("title", m.title).kvInt("size", (long long)m.size).kv("sha256", m.sha256).endObject();
    w.kv("updateAvailable", differs).kv("canUpdate", differs && singleFile()).kv("releaseOlder", older).kv("page", page());
    w.endObject();
    return w.text();
}

// Put newFile in the place of target (the running exe): the running file is renamed aside (Windows allows that), the new one copied in and
// read back. Anything that fails puts the old file back. The ".old" file is removed by the next start (cleanup()).
inline bool swapIn(const std::wstring &target, const std::wstring &newFile, const std::string &sha, std::string &err) {
    const std::wstring old = target + L".old";
    SetFileAttributesW(old.c_str(), FILE_ATTRIBUTE_NORMAL); DeleteFileW(old.c_str());
    if (win::isFile(old)) { err = "An earlier update is still being cleaned up. Close every GoTVR Launcher window and try again."; return false; }
    if (!MoveFileExW(target.c_str(), old.c_str(), 0)) { err = "The launcher cannot rename itself in " + win::utf8(win::parent(target)) + ". Move GoTVRLauncher.exe to a folder you can write to (Desktop, Documents), or download the new one from the releases page."; return false; }
    bool ok = CopyFileW(newFile.c_str(), target.c_str(), TRUE) && win::sha256File(target) == sha;
    if (!ok) {
        DeleteFileW(target.c_str());
        if (!MoveFileExW(old.c_str(), target.c_str(), 0)) err = "The update could not be written and the previous launcher is now named " + win::utf8(old) + ". Rename it back to GoTVRLauncher.exe.";
        else err = "The new launcher could not be written to " + win::utf8(win::parent(target)) + " (disk full or protected folder?). Nothing was changed.";
        return false;
    }
    return true;
}

// Download the release named by GitHub's latest.json, verify it, replace this exe. On success the caller starts the new exe and exits.
inline std::string apply(const std::function<void(const std::string &, unsigned long long, unsigned long long)> &progress, std::string &err, std::string &code) {
    if (!singleFile()) { code = "folder"; err = "This is the folder version of the launcher, which does not replace itself. Download the new GoTVRLauncher.exe from the releases page."; return ""; }
    Manifest m;
    if (!fetchManifest(m, err)) { code = "network"; return ""; }
    if (m.sha256 == selfSha()) { code = "current"; err = "This launcher is already the newest release."; return ""; }
    if (olderThanThis(m)) { code = "older"; err = "The newest release on GitHub (" + m.tag + ") is older than this launcher, so it was not installed. Nothing was changed."; return ""; }
    const std::wstring dir = win::join(svc::stateDir(), L"update"), part = win::join(dir, L"GoTVRLauncher.download");
    bundle::removeTree(dir);
    if (!win::makeDirs(dir)) { code = "io"; err = "Cannot create " + win::utf8(dir) + "."; return ""; }
    if (progress) progress("download", 0, m.size);
    net::Result r = net::get(win::wide(std::string("https://github.com/") + kRepo + "/releases/download/" + m.tag + "/" + kAsset), part, kMaxExe,
                             [&](unsigned long long got, unsigned long long total) { if (progress) progress("download", got, total ? total : m.size); });
    if (!r.ok) { code = "network"; err = r.error; bundle::removeTree(dir); return ""; }
    if (progress) progress("verify", m.size, m.size);
    std::string data;
    const bool read = win::readFile(part, data);
    if (!read || data.size() != m.size || data.compare(0, 2, "MZ") != 0 || win::sha256(data) != m.sha256) {
        bundle::removeTree(dir); code = "verify";
        err = "The downloaded launcher does not match the release's checksum, so it was discarded. A new release may have been published this very minute - try again.";
        return "";
    }
    data.clear(); data.shrink_to_fit();
    if (progress) progress("install", m.size, m.size);
    const bool ok = swapIn(exePath(), part, m.sha256, err);
    bundle::removeTree(dir);
    if (!ok) { code = "io"; return ""; }
    json::Writer w; w.beginObject().kv("tag", m.tag).kv("commit", m.commit).kv("restart", true).endObject();
    return w.text();
}

inline bool startNew() {
    std::wstring cmd = L"\"" + exePath() + L"\" --updated";
    STARTUPINFOW si = {sizeof si}; PROCESS_INFORMATION pi = {};
    std::vector<wchar_t> buf(cmd.begin(), cmd.end()); buf.push_back(0);
    if (!CreateProcessW(exePath().c_str(), buf.data(), nullptr, nullptr, FALSE, 0, nullptr, win::parent(exePath()).c_str(), &si, &pi)) return false;
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return true;
}

// The previous exe of an update, left beside this one: removed once the old process is gone.
inline void cleanup(int tries = 1) {
    const std::wstring old = exePath() + L".old";
    for (int i = 0; i < tries && win::isFile(old); ++i) { SetFileAttributesW(old.c_str(), FILE_ATTRIBUTE_NORMAL); if (DeleteFileW(old.c_str())) break; Sleep(150); }
}

} // namespace update
