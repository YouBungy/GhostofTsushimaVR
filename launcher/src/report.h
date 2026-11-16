// The problem report: one ZIP with the session's logs, made on the player's own PC for them to attach to a GitHub issue.
// Nothing is sent anywhere. Reading never writes; the only file written is the ZIP, where the player chose.
//
// What goes in (from the settings folder of the installed mod - profile.h): gotvr.log / host.log and the session before them
// (gotvr.prev.log / host.prev.log: a restart moves a crashed session there), the crash note GoTVRHost wrote when the game ended badly
// (crash-session.json, mod/src/crash_watch.h), cheeky-status.json, the OFXR settings, report.txt (versions, checksums, the crash lines, the
// player's own words) and - only when asked - gotvr.ini. Every text file goes through redact(): the Windows user name in paths and the
// computer name are replaced before anything is packed.
#pragma once
#include "services.h"
#include "inifiles.h"
#include "update.h"
extern "C" {
#include "miniz.h"
}
#include <shobjidl.h>

namespace report {

constexpr unsigned long long kMaxLog = 96ull << 20;    // a log larger than this keeps its first 8 MB and its last 88 MB
constexpr unsigned long long kHead = 8ull << 20;
constexpr unsigned long long kAttachLimit = 25ull << 20;   // GitHub's limit for a file attached to an issue

inline char lower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c; }
inline void replaceNoCase(std::string &t, const std::string &what, const std::string &with) {
    if (what.empty() || t.size() < what.size()) return;
    std::string w = what; for (auto &c : w) c = lower(c);
    std::string out; out.reserve(t.size()); size_t i = 0; const size_t n = t.size(), m = w.size();
    while (i < n) {
        bool hit = i + m <= n && lower(t[i]) == w[0];
        for (size_t k = 1; hit && k < m; ++k) hit = lower(t[i + k]) == w[k];
        if (hit) { out += with; i += m; } else out += t[i++];
    }
    t.swap(out);
}
struct Private { std::string profile, user, computer; };   // the profile folder, the user's name, the PC's name (UTF-8)
inline Private whoAmI() {
    Private p; wchar_t b[512]; DWORD n = 512;
    if (GetEnvironmentVariableW(L"USERPROFILE", b, 512)) p.profile = win::utf8(b);
    n = 512; if (GetUserNameW(b, &n)) p.user = win::utf8(b);
    n = 512; if (GetComputerNameW(b, &n)) p.computer = win::utf8(b);
    return p;
}
// The player's Windows name is in every path under their profile; the computer name is in some runtime lines. Neither helps find a bug.
inline void redact(std::string &t, const Private &p) {
    auto both = [&](std::string what, const std::string &with) {
        replaceNoCase(t, what, with);
        std::string fwd = what, dbl; for (auto &c : fwd) if (c == '\\') c = '/';
        for (char c : what) { dbl += c; if (c == '\\') dbl += '\\'; }
        if (fwd != what) replaceNoCase(t, fwd, with);
        if (dbl != what) replaceNoCase(t, dbl, with);   // paths inside JSON
    };
    if (p.profile.size() > 3) both(p.profile, "%USERPROFILE%");
    if (p.user.size() >= 2) { both("\\Users\\" + p.user + "\\", "\\Users\\<user>\\"); both("\\Users\\" + p.user, "\\Users\\<user>"); }
    if (p.computer.size() >= 4) replaceNoCase(t, p.computer, "<pc>");
}

struct Item { std::string name, label, note; std::wstring path; bool text = true, settings = false; };
// Every file a report may hold, whether or not it is there.
inline std::vector<Item> items(const std::wstring &game) {
    const std::wstring d = svc::modDir(game);
    std::vector<Item> v = {
        {"gotvr.log", "Mod log", "this session", win::join(d, L"gotvr.log")},
        {"host.log", "VR host log", "this session", win::join(d, L"host.log")},
        {"gotvr.prev.log", "Mod log, session before", "the session before the last start", win::join(d, L"gotvr.prev.log")},
        {"host.prev.log", "VR host log, session before", "the session before the last start", win::join(d, L"host.prev.log")},
        {"crash-session.json", "Crash note", "written by GoTVRHost when the game ended badly", win::join(d, L"crash-session.json")},
        {"cheeky-status.json", "Foveated DLSS status", "from the last session", win::join(d, L"cheeky-status.json")},
    };
    for (auto &f : inifiles::all()) {
        const std::string id = f.id; if (id == "cheeky") continue;
        Item it{id == "gotvr" ? "settings/gotvr.ini" : "settings/" + id + ".ini", id == "gotvr" ? "Your settings (gotvr.ini)" : f.label, "", inifiles::path(game, f)};
        it.settings = id == "gotvr"; v.push_back(it);
    }
    return v;
}

inline bool readCapped(const std::wstring &p, std::string &out, bool &cut, unsigned long long kMaxLog = report::kMaxLog, unsigned long long kHead = report::kHead) {
    cut = false; const win::FileInfo i = win::info(p); if (!i.present) return false;
    if (i.size <= kMaxLog) return win::readFile(p, out);
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    auto part = [&](unsigned long long at, unsigned long long n, std::string &to) {
        LARGE_INTEGER li; li.QuadPart = (LONGLONG)at; if (!SetFilePointerEx(h, li, nullptr, FILE_BEGIN)) return false;
        const size_t base = to.size(); to.resize(base + (size_t)n); unsigned long long got = 0;
        while (got < n) { DWORD r = 0; if (!ReadFile(h, &to[base + (size_t)got], (DWORD)std::min<unsigned long long>(n - got, 1u << 20), &r, nullptr) || !r) break; got += r; }
        to.resize(base + (size_t)got); return got == n;
    };
    bool ok = part(0, kHead, out); out += "\r\n\r\n[... the middle of this log was left out of the report: the file is larger than 96 MB ...]\r\n\r\n";
    ok = ok && part(i.size - (kMaxLog - kHead), kMaxLog - kHead, out);
    CloseHandle(h); cut = true; return ok;
}

// The lines of a log's end that name a crash or a freeze (the mod's own crash / hang logger writes them).
inline std::vector<std::string> crashLines(const std::string &log, size_t most = 8) {
    std::vector<std::string> out; const size_t from = log.size() > (1u << 20) ? log.size() - (1u << 20) : 0; size_t i = from;
    while (i < log.size()) {
        size_t e = log.find('\n', i); if (e == std::string::npos) e = log.size();
        if (i > from || from == 0) {
            std::string l = log.substr(i, e - i); while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
            const bool hit = l.find("] CRASH") != std::string::npos || l.compare(0, 6, "CRASH:") == 0 || l.find("] HANG") != std::string::npos || l.find("device-removed") != std::string::npos || l.find("DEVICE REMOVED") != std::string::npos;
            if (hit) { if (l.size() > 600) { l.resize(600); l += " ..."; } out.push_back(l); }
        }
        i = e + 1;
    }
    if (out.size() > most) out.erase(out.begin(), out.end() - most);
    return out;
}

struct Crash { bool found = false, fresh = false; std::string when, code, reason, summary; };
// GoTVRHost's note about the game's end. "fresh" = no newer session has replaced the logs it speaks of.
inline Crash crashNote(const std::wstring &game) {
    Crash c; std::string t; json::Value v; const std::wstring d = svc::modDir(game);
    if (!win::readFile(win::join(d, L"crash-session.json"), t) || t.size() > 65536 || !json::parse(t, v) || v.type != json::Value::Object) return c;
    c.found = true; c.when = v.str("when"); c.code = v.str("exitCode"); c.reason = v.str("reason"); c.summary = v.str("summary");
    if (c.when.size() > 40) c.when.resize(40); if (c.code.size() > 20) c.code.resize(20); if (c.reason.size() > 40) c.reason.resize(40); if (c.summary.size() > 800) c.summary.resize(800);
    const win::FileInfo note = win::info(win::join(d, L"crash-session.json")), log = win::info(win::join(d, L"gotvr.log"));
    c.fresh = note.present && (!log.present || log.ageSeconds() < 0 || note.ageSeconds() < 0 || log.ageSeconds() + 120 >= note.ageSeconds());   // the log has not been written since (a new start writes it)
    return c;
}

// What the Report page shows before anything is made. {profile, crash:{...}, lines:[...], files:[{name,label,note,present,size,modified,settings}], issues, gameRunning}
inline std::string session(const std::wstring &game) {
    const Private me = whoAmI(); const Crash c = crashNote(game);
    json::Writer w; w.beginObject().kv("profile", win::utf8(prof::name(game))).kv("gameRunning", svc::gameRunning());
    w.key("crash").beginObject().kv("found", c.found).kv("fresh", c.fresh).kv("when", c.when).kv("exitCode", c.code).kv("reason", c.reason);
    { std::string s = c.summary; redact(s, me); w.kv("summary", s); } w.endObject();
    w.key("lines").beginArray();
    { std::string log; bool cut = false; const std::wstring d = svc::modDir(game);
      if (win::info(win::join(d, L"gotvr.log")).size <= kMaxLog && readCapped(win::join(d, L"gotvr.log"), log, cut)) for (auto &l : crashLines(log, 4)) { std::string s = l; redact(s, me); w.str(s); } }
    w.endArray();
    w.key("files").beginArray();
    for (auto &it : items(game)) { const win::FileInfo i = win::info(it.path);
        w.beginObject().kv("name", it.name).kv("label", it.label).kv("note", it.note).kv("present", i.present).kvInt("size", (long long)i.size).kv("modified", i.modified).kv("settings", it.settings).endObject(); }
    w.endArray();
    w.kv("issues", std::string("https://github.com/") + update::kRepo + "/issues/new");
    w.endObject();
    return w.text();
}

inline std::string osVersion() {
    typedef LONG(WINAPI *Fn)(OSVERSIONINFOW *); OSVERSIONINFOW v = {sizeof v};
    HMODULE nt = GetModuleHandleW(L"ntdll.dll"); Fn f = nt ? (Fn)(void *)GetProcAddress(nt, "RtlGetVersion") : nullptr;
    if (!f || f(&v) != 0) return "Windows (version not read)";
    char b[96]; snprintf(b, sizeof b, "Windows %lu.%lu build %lu", v.dwMajorVersion, v.dwMinorVersion, v.dwBuildNumber); return b;
}

struct Built { std::string zip; std::vector<std::pair<std::string, unsigned long long>> files; std::vector<std::string> notes; };
// Build the archive in memory. description is the player's own text (kept as typed, redacted like everything else).
inline bool build(const std::wstring &game, const std::string &description, bool includeSettings, Built &out, std::string &err) {
    const Private me = whoAmI(); const Crash c = crashNote(game);
    mz_zip_archive z; memset(&z, 0, sizeof z);
    if (!mz_zip_writer_init_heap(&z, 0, 1 << 20)) { err = "The archive could not be started (out of memory?)."; return false; }
    auto add = [&](const std::string &name, const std::string &data) {
        if (!mz_zip_writer_add_mem(&z, name.c_str(), data.data(), data.size(), MZ_DEFAULT_LEVEL)) return false;
        out.files.push_back({name, (unsigned long long)data.size()}); return true;
    };
    std::string firstLog; bool ok = true;
    for (auto &it : items(game)) {
        if (it.settings && !includeSettings) continue;
        std::string data; bool cut = false;
        if (!readCapped(it.path, data, cut)) { if (win::info(it.path).present) out.notes.push_back(it.name + ": present but could not be read"); continue; }
        redact(data, me);
        if (cut) out.notes.push_back(it.name + ": larger than 96 MB, the middle was left out");
        if (it.name == "gotvr.log") firstLog = data;
        if (!add(it.name, data)) { ok = false; break; }
    }
    if (ok) {
        const std::wstring d = svc::modDir(game);
        std::string r = "GoTVR problem report\r\n====================\r\n";
        { SYSTEMTIME st; GetLocalTime(&st); char b[64]; snprintf(b, sizeof b, "%04u-%02u-%02u %02u:%02u:%02u (local time)", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond); r += std::string("Made: ") + b + "\r\n"; }
        r += std::string("Launcher: ") + (GOTVR_RELEASE_TAG[0] ? GOTVR_RELEASE_TAG : "not a GitHub release") + (GOTVR_RELEASE_COMMIT[0] ? std::string(" (") + GOTVR_RELEASE_COMMIT + ")" : "") + "\r\n";
        r += "System: " + osVersion() + "\r\n";
        r += "Settings folder of the installed mod: " + win::utf8(prof::name(game)) + (prof::isTest(game) ? " (a test build)" : "") + "\r\n";
        auto fileLine = [&](const char *what, const std::wstring &p) { const win::FileInfo i = win::info(p);
            r += std::string(what) + ": " + (i.present ? std::to_string(i.size) + " bytes, " + i.modified + ", SHA-256 " + win::sha256File(p) : std::string("not found")) + "\r\n"; };
        fileLine("xinput1_4.dll (the mod)", win::join(game, L"xinput1_4.dll"));
        fileLine("GoTVRHost.exe", win::join(d, svc::kHostExe));
        r += "\r\nHow the game ended\r\n------------------\r\n";
        if (c.found) r += std::string("GoTVRHost's note") + (c.fresh ? "" : " (from an EARLIER session - the logs have been written again since)") + ": " + c.when + ", exit code " + (c.code.empty() ? "unknown" : c.code) + ", " + c.reason + "\r\n" + c.summary + "\r\n";
        else r += "No crash note from GoTVRHost (the game ended normally, or the report was made by hand).\r\n";
        const auto lines = crashLines(firstLog);
        if (!lines.empty()) { r += "\r\nCrash / freeze lines at the end of gotvr.log:\r\n"; for (auto &l : lines) r += l + "\r\n"; }
        r += "\r\nWhat the player wrote\r\n---------------------\r\n" + (description.empty() ? std::string("(nothing)") : description) + "\r\n";
        r += "\r\nIn this archive\r\n---------------\r\n";
        for (auto &f : out.files) r += f.first + " (" + std::to_string(f.second) + " bytes)\r\n";
        if (!includeSettings) r += "gotvr.ini was not included (the player did not tick it).\r\n";
        for (auto &n : out.notes) r += "Note: " + n + "\r\n";
        r += "\r\nThe Windows user name in paths and the computer name were replaced before packing.\r\n";
        redact(r, me);
        ok = add("report.txt", r);
    }
    void *buf = nullptr; size_t size = 0;
    if (ok) ok = mz_zip_writer_finalize_heap_archive(&z, &buf, &size) != 0;
    if (ok) out.zip.assign((const char *)buf, size);
    if (buf) mz_free(buf);
    mz_zip_writer_end(&z);
    if (!ok) { err = "The report archive could not be built."; return false; }
    return true;
}

inline std::wstring defaultName() { return L"GoTVR-report-" + win::stamp() + L".zip"; }

// Ask where to save (Desktop first). Empty = cancelled.
inline std::wstring askWhere(HWND owner) {
    IFileSaveDialog *dlg = nullptr; std::wstring out;
    if (FAILED(CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) return win::join(win::knownFolder(FOLDERID_Desktop), defaultName());   // no dialog: the Desktop
    COMDLG_FILTERSPEC spec[] = {{L"ZIP archive", L"*.zip"}};
    dlg->SetFileTypes(1, spec); dlg->SetDefaultExtension(L"zip"); dlg->SetFileName(defaultName().c_str()); dlg->SetTitle(L"Save the GoTVR report");
    DWORD opt = 0; dlg->GetOptions(&opt); dlg->SetOptions(opt | FOS_FORCEFILESYSTEM | FOS_OVERWRITEPROMPT | FOS_PATHMUSTEXIST);
    { IShellItem *si = nullptr; const std::wstring desk = win::knownFolder(FOLDERID_Desktop);
      if (!desk.empty() && SUCCEEDED(SHCreateItemFromParsingName(desk.c_str(), nullptr, IID_PPV_ARGS(&si)))) { dlg->SetDefaultFolder(si); si->Release(); } }
    if (SUCCEEDED(dlg->Show(owner))) { IShellItem *res = nullptr; PWSTR p = nullptr;
        if (SUCCEEDED(dlg->GetResult(&res)) && SUCCEEDED(res->GetDisplayName(SIGDN_FILESYSPATH, &p))) { out = p; CoTaskMemFree(p); }
        if (res) res->Release(); }
    dlg->Release();
    return out;
}

// Build and write. {path, size, tooBig, files:[{name,size}], notes:[...]}
inline std::string create(const std::wstring &game, const std::string &description, bool includeSettings, const std::wstring &target, std::string &err, std::string &code) {
    if (target.empty()) { code = "cancelled"; err = "No report was saved."; return ""; }
    { std::wstring l = target; for (auto &c : l) c = towlower(c); if (l.size() < 5 || l.compare(l.size() - 4, 4, L".zip") != 0) { code = "invalid"; err = "The report is saved as a .zip file."; return ""; } }
    std::string text = description; if (text.size() > 4000) text.resize(4000);
    Built b; if (!build(game, text, includeSettings, b, err)) { code = "build"; return ""; }
    std::wstring e;
    if (!win::writeFileAtomic(target, b.zip, &e)) { code = "io"; err = "The report could not be saved to " + win::utf8(target) + ": " + win::utf8(e) + "."; return ""; }
    json::Writer w; w.beginObject().kv("path", win::utf8(target)).kvInt("size", (long long)b.zip.size()).kv("tooBig", b.zip.size() > kAttachLimit);
    w.key("files").beginArray(); for (auto &f : b.files) w.beginObject().kv("name", f.first).kvInt("size", (long long)f.second).endObject(); w.endArray();
    w.key("notes").beginArray(); for (auto &n : b.notes) w.str(n); w.endArray();
    w.endObject();
    return w.text();
}

// Show a saved report in its folder (only the file this launcher just wrote is ever passed here).
inline bool reveal(const std::wstring &file) {
    if (!win::isFile(file)) return false;
    const std::wstring arg = L"/select,\"" + file + L"\"";
    return (INT_PTR)ShellExecuteW(nullptr, L"open", L"explorer.exe", arg.c_str(), nullptr, SW_SHOWNORMAL) > 32;
}
inline bool openIssues() {
    const std::wstring url = win::wide(std::string("https://github.com/") + update::kRepo + "/issues/new");
    return (INT_PTR)ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL) > 32;
}

// The launcher leaves its own path where GoTVRHost can find it, so that a crash can bring it back on the Report page.
inline void rememberLauncher(const std::wstring &exe) {
    win::makeDirs(svc::stateDir());
    const std::wstring p = win::join(svc::stateDir(), L"launcher-path.txt"); std::string was;
    const std::string now = win::utf8(exe);
    if (!win::readFile(p, was) || was != now) win::writeFileAtomic(p, now);
}

} // namespace report
