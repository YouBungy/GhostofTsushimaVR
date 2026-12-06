// The problem report: one ZIP with the session's logs, made on the player's own PC for them to attach to a GitHub issue.
// Nothing is sent anywhere. Reading never writes; the only file written is the ZIP, where the player chose.
//
// What goes in (from the settings folder of the installed mod - profile.h): gotvr.log / host.log and the session before them
// (gotvr.prev.log / host.prev.log: a restart moves a crashed session there), the crash note GoTVRHost wrote when the game ended badly
// (crash-session.json, mod/src/crash_watch.h), recent history, bounded Cheeky/OFXR logs,
// report-time hardware/runtime/component inventory, and OFXR settings. GoTVR and
// Cheeky settings follow the include-settings choice. All collected text, including
// hardware and source metadata, is redacted before packing. Nothing enables logging.
#pragma once
#include "services.h"
#include "inifiles.h"
#include "update.h"
#include "runtime.h"
#include "report_system.h"
#include "report_incident.h"
#include "report_launch_fault.h"
#include "report_gpu_dump.h"
#include "gamegfx.h"
extern "C" {
#include "miniz.h"
}
#include <shobjidl.h>
#include <deque>
#include <string_view>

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

constexpr unsigned long long kExtraLog = 4ull << 20;
struct Item {
    std::string name, label, note; std::wstring path; bool text = true, settings = false;
    unsigned long long maxBytes = kMaxLog, headBytes = kHead;
};
// Only named diagnostic files, never a recursive directory/archive sweep. Limit
// both file count and content, and keep timestamps so an older fault is not
// mistaken for this launch. Reparse points are not followed.
inline void recent(std::vector<Item> &out, const std::wstring &dir, const wchar_t *pattern,
                   const std::string &prefix, const std::string &label, unsigned limit,
                   bool shared = false) {
    if (GetFileAttributesW(dir.c_str()) == INVALID_FILE_ATTRIBUTES ||
        (GetFileAttributesW(dir.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)) return;
    struct Found { std::wstring name; unsigned long long time; };
    std::vector<Found> files; WIN32_FIND_DATAW data{};
    HANDLE h = FindFirstFileW(win::join(dir, pattern).c_str(), &data);
    if (h == INVALID_HANDLE_VALUE) return;
    FILETIME now{}; GetSystemTimeAsFileTime(&now);
    const auto current = (static_cast<unsigned long long>(now.dwHighDateTime) << 32) | now.dwLowDateTime;
    do {
        if (data.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        const auto time = (static_cast<unsigned long long>(data.ftLastWriteTime.dwHighDateTime) << 32) | data.ftLastWriteTime.dwLowDateTime;
        if (shared && current > time && current - time > 2ull * 86400 * 10000000) continue;
        files.push_back({data.cFileName, time});
    } while (FindNextFileW(h, &data));
    FindClose(h);
    std::sort(files.begin(), files.end(), [](const Found &a, const Found &b) { return a.time != b.time ? a.time > b.time : a.name > b.name; });
    if (files.size() > limit) files.resize(limit);
    for (const auto &file : files) {
        const auto path = win::join(dir, file.name);
        const auto name = prefix + win::utf8(file.name);
        if (std::any_of(out.begin(), out.end(), [&](const Item &i) { return i.name == name; })) continue;
        out.push_back({name, label, std::string(shared ? "shared companion log; session association unverified; " : "") +
            "modified " + win::info(path).modified, path, true, false, kExtraLog, 512ull << 10});
    }
}
inline std::wstring nativeGameLogDir() {
#ifdef GOTVR_TEST_STATE
    return win::join(win::exeDir(), L"report-native-game");
#else
    PWSTR path = nullptr;
    const HRESULT hr = SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DONT_VERIFY, nullptr, &path);
    std::wstring dir;
    if (SUCCEEDED(hr) && path) dir = win::join(path, L"Ghost of Tsushima DIRECTOR'S CUT");
    CoTaskMemFree(path);
    return dir;
#endif
}
// The game's log also holds account/session identifiers. Keep only native
// graphics channels and named startup events, then apply normal path redaction.
inline std::string nativeRendererLines(const std::string &data) {
    std::string output;
    for (size_t pos = 0; pos < data.size();) {
        const auto newline = data.find('\n', pos);
        const auto end = newline == std::string::npos ? data.size() : newline + 1;
        const std::string_view line(data.data() + pos, end - pos);
        const auto marker = line.find(" > ");
        if (marker != std::string_view::npos) {
            const auto entry = line.substr(marker + 3);
            for (const auto prefix : {"[D3D]", "[D3D12]", "[DXGI]", "[NxUpscaler]", "[NxFfx]",
                    "[NxSwapChainImpl]", "[SwapChain]", "[Render]", "[Upscaler]", "[NxApp] Streamline",
                    "[Startup] Creating compute command queue", "[Startup] Creating copy command queue",
                    "[Startup] Build:"}) {
                if (entry.rfind(prefix, 0) == 0) { output.append(line.data(), line.size()); break; }
            }
        }
        pos = end;
    }
    return output;
}
inline std::wstring sharedTemp() {
#ifdef GOTVR_TEST_STATE
    return win::join(win::exeDir(), L"report-shared-temp");
#else
    wchar_t path[32768]{}; DWORD n = GetTempPathW(32768, path);
    return n && n < 32768 ? std::wstring(path, n) : std::wstring();
#endif
}
inline std::wstring sharedOfxrLogs() {
#ifdef GOTVR_TEST_STATE
    return win::join(win::exeDir(), L"report-shared-ofxr");
#else
    return win::join(win::knownFolder(FOLDERID_LocalAppData), L"ofxr-bridge\\Logs");
#endif
}
// Existing pre-save evidence is needed when any unrelated launcher edit is
// reported to change rendering. Never create a backup or touch settings here.
inline void settingHistory(std::vector<Item> &out, const std::wstring &dir, const wchar_t *pattern,
                           const std::string &prefix, const std::string &label) {
    const auto first = out.size();
    recent(out, dir, pattern, prefix, label, 8);
    for (size_t i = first; i < out.size(); ++i) {
        out[i].settings = true; out[i].maxBytes = 256ull << 10; out[i].headBytes = 64ull << 10;
        out[i].note += "; pre-write backup, not proof the save/launch completed";
    }
}
inline std::string graphicsSnapshot() {
    std::wstring path = gamegfx::kKey; HKEY key = nullptr;
    const auto status = startup_graphics::openProfile(path, KEY_READ, key);
    json::Writer w; w.beginObject()
        .kv("scope", "Current user's saved game graphics at report time; session logs establish what actually ran")
        .kv("key", "HKCU\\" + win::utf8(path)).kv("exists", status == ERROR_SUCCESS).kvInt("openStatus", status);
    w.key("values").beginObject();
    // Include native fields the launcher does not expose, such as native caps.
    // Only DWORD graphics values, bounded; no arbitrary registry strings/blobs.
    bool complete = status == ERROR_SUCCESS;
    if (key) {
        complete = false;
        for (DWORD i = 0; i < 512; ++i) {
            wchar_t name[256]{}; DWORD chars = 256, type = 0, value = 0, bytes = sizeof value;
            const auto result = RegEnumValueW(key, i, name, &chars, nullptr, &type, (BYTE *)&value, &bytes);
            if (result == ERROR_NO_MORE_ITEMS) { complete = true; break; }
            if (result == ERROR_SUCCESS && type == REG_DWORD && bytes == sizeof value)
                w.kvInt(win::utf8(std::wstring(name, chars)).c_str(), value);
        }
        RegCloseKey(key);
    }
    w.endObject().kv("enumerationComplete", complete).endObject(); return w.text();
}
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
        {"components/ofxr-manifest.json", "OFXR installed version", "private layer version and library path; not proof it loaded",
            win::join(prof::ofxrLayerDir(game), L"XR_APILAYER_OFXRBridge.json"), true, false, 65536, 8192},
    };
    for (auto &f : inifiles::all()) {
        const std::string id = f.id;
        Item it{id == "gotvr" ? "settings/gotvr.ini" : "settings/" + id + ".ini", id == "gotvr" ? "Your settings (gotvr.ini)" : f.label, "", inifiles::path(game, f)};
        it.settings = id == "gotvr" || id == "cheeky"; v.push_back(it);
    }
    settingHistory(v, d, L"gotvr.ini.launcher-*.bak", "settings/history/", "GoTVR before a launcher save");
    const auto backups = win::join(svc::stateDir(), L"backups");
    settingHistory(v, backups, L"game-graphics-*.json", "settings/history/", "Game graphics before a launcher save");
    settingHistory(v, backups, L"startup-graphics-*.json", "settings/history/", "Game graphics before launch preparation");
    recent(v, win::join(d, L"log-history"), L"gotvr-*.log", "history/", "Earlier mod session", 8);
    recent(v, win::join(d, L"log-history"), L"host-*.log", "history/", "Earlier VR-host session", 8);
    const auto nativeDir = nativeGameLogDir();
    if (!nativeDir.empty())
        recent(v, nativeDir, L"Ghost of Tsushima DIRECTOR'S CUT.log", "native/", "Game renderer and graphics device errors", 1);
    recent(v, win::join(game, L"CheekyFoveatedDLSS"), L"Cheeky*.log", "cheeky/", "Cheeky diagnostic log", 8);
    {   // 0.22.282 the eye pictures the mod (auto-mod-*) and GoTVRHost (auto-host-*) take by themselves after a minute of stereo gameplay: binary, whole, never redacted
        const auto first = v.size(); const auto fl = win::join(d, L"flash");
        recent(v, fl, L"auto-mod-*.bmp", "pictures/", "Eye picture taken automatically", 2);
        recent(v, fl, L"auto-host-*.bmp", "pictures/", "Eye picture taken automatically", 2);
        recent(v, fl, L"auto-hud-*.bmp", "pictures/", "HUD picture taken automatically (look-at mode)", 3);   // 27 Nov
        for (size_t i = first; i < v.size(); ++i) { v[i].text = false; v[i].maxBytes = 8ull << 20; v[i].headBytes = 8ull << 20; v[i].note += v[i].name.find("auto-hud-") != std::string::npos ? "; the whole HUD image as the game drew it, half size, in look-at mode" : "; full-resolution centre crop of one eye image (auto-mod: the game's image, auto-host: what went to the headset)"; } }
    const auto temp = sharedTemp();
    if (!temp.empty()) {
        recent(v, temp, L"CheekyFoveatedDLSS_crash.log", "cheeky/shared/", "Cheeky crash log", 1, true);
        recent(v, temp, L"CheekyOpenXR-*.log", "cheeky/shared/", "Cheeky OpenXR startup log", 3, true);
    }
    const auto ofxr = prof::ofxrLayerDir(game);
    recent(v, ofxr, L"ofxr-bridge-flight-*.log", "ofxr/", "OFXR flight log", 3);
    recent(v, ofxr, L"ofxr-benchmark-*.log", "ofxr/", "OFXR performance log", 3);
    recent(v, ofxr, L"ofxr-worker-failure-*.log", "ofxr/", "OFXR failure log", 2);
    recent(v, ofxr, L"ofxr-worker-failure-*.txt", "ofxr/", "OFXR failure details", 2);
    const auto shared = sharedOfxrLogs();
    if (!shared.empty()) {
        recent(v, shared, L"ofxr-bridge-flight-*.log", "ofxr/shared/", "Shared OFXR flight log", 2, true);
        recent(v, shared, L"ofxr-worker-failure-*.log", "ofxr/shared/", "Shared OFXR failure log", 2, true);
    }
    return v;
}

inline bool modSessionLog(const std::string& name) {
    return name=="gotvr.log" || name=="gotvr.prev.log" || name.rfind("history/gotvr-",0)==0;
}
inline bool bladeEvent(std::string_view line) {
    if(line.size()<10 || line.front()!='[')return false;
    size_t i=1;while(i<line.size() && line[i]>='0' && line[i]<='9')++i;
    return i>1 && i<=21 && line.substr(i,8)=="] BLADE:";
}
// A long prior session has a 4 MiB report allowance. Keep its recent blade
// events even if the normal head/tail selection splits or omits the lines.
// Read in fixed blocks and never export unrelated text from the gap.
template<class Read>
inline void appendBladeEvents(Read& read,unsigned long long size,unsigned long long head,unsigned long long tail,std::string& out) {
    constexpr unsigned long long window=64ull<<20, maxLine=2048;
    const auto first=tail-head>window?tail-window:head;
    const auto start=first>maxLine?first-maxLine:0, end=std::min(size,tail+maxLine);
    std::deque<std::string> keep;
    std::string line,block;bool skip=start!=0,overflow=false;
    auto lineAt=start;
    for(auto at=start;at<end;){
        block.clear();
        if(!read(at,std::min(end-at,256ull<<10),block)){out+="[Blade event excerpt unavailable]\r\n";return;}
        for(size_t i=0;i<block.size();){
            const auto lf=block.find('\n',i);
            const size_t next=lf==std::string::npos?block.size():lf;
            if(!skip){
                if(line.size()+next-i<=maxLine)line.append(block,i,next-i);
                else {line.clear();skip=true;}
            }
            if(lf==std::string::npos)break;
            if(!skip && lineAt<tail && at+lf>=head && bladeEvent(line)){
                if(keep.size()==64){keep.pop_front();overflow=true;}
                keep.push_back(line);
            }
            line.clear();skip=false;i=lf+1;lineAt=at+i;
        }
        at+=block.size();
    }
    if(first>head)out+="[Blade event excerpt scanned the last 64 MiB of the omitted middle]\r\n";
    if(overflow)out+="[Blade event excerpt limited to the latest 64 matching lines]\r\n";
    for(const auto& match:keep){out+=match;out+='\n';}
}
inline bool readCapped(const std::wstring &p, std::string &out, bool &cut, unsigned long long kMaxLog = report::kMaxLog, unsigned long long kHead = report::kHead, bool keepBlade=false) {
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
    bool ok = part(0, kHead, out); out += "\r\n\r\n[... the middle of this log was left out of the report: bounded to " + std::to_string(kMaxLog) + " bytes ...]\r\n\r\n";
    const auto tail=i.size-(kMaxLog-kHead);
    if(ok && keepBlade)appendBladeEvents(part,i.size,kHead,tail,out);
    ok = ok && part(tail,kMaxLog-kHead,out);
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
    std::string firstLog,nativeLog; report_incident::Time modWrite=0,nativeWrite=0;bool ok = true;
    std::string system = report_system::snapshot(game, osVersion()); redact(system, me);
    ok = add("system.json", system);
    if (ok && includeSettings) {
        std::string graphics = graphicsSnapshot(); redact(graphics, me);
        ok = add("settings/game-graphics.json", graphics);
    }
    json::Writer inventory; inventory.beginArray();
    unsigned cheekyLogs = 0, ofxrLogs = 0;
    for (auto &it : items(game)) {
        if (!ok) break;
        const auto file = win::info(it.path);
        std::string source = win::utf8(it.path); redact(source, me);
        inventory.beginObject().kv("archiveName", it.name).kv("source", source)
            .kv("present", file.present).kvInt("bytes", file.size).kv("modified", file.modified).kv("note", it.note);
        if (it.settings && !includeSettings) { inventory.kv("included", false).kv("reason", "settings excluded by player").endObject(); continue; }
        std::string data; bool cut = false;
        if (!readCapped(it.path, data, cut, it.maxBytes, it.headBytes, modSessionLog(it.name))) {
            inventory.kv("included", false).kv("reason", file.present ? "could not be read" : "not found").endObject();
            out.notes.push_back(it.name + (file.present ? ": present but could not be read" : ": not found")); continue;
        }
        inventory.kv("included", true).kv("truncated", cut).endObject();
        if (it.name.rfind("native/", 0) == 0) data = nativeRendererLines(data);
        if (it.text) redact(data, me);   // 0.22.282 pictures are not text
        if (cut) out.notes.push_back(it.name + ": exceeded the " + std::to_string(it.maxBytes >> 20) + " MB limit; kept its start and end");
        if (it.name == "gotvr.log") {firstLog=data;modWrite=report_incident::modified(it.path);}
        if (it.name.rfind("native/",0)==0) {nativeLog=data;nativeWrite=report_incident::modified(it.path);}
        if (!add(it.name, data)) { ok = false; break; }
        if (it.name.rfind("cheeky/", 0) == 0) ++cheekyLogs;
        if (it.name.rfind("ofxr/", 0) == 0) ++ofxrLogs;
    }
    inventory.endArray();
    if (ok) { std::string text = inventory.text(); redact(text, me); ok = add("report-files.json", text); }
    auto incident=report_incident::identify(nativeLog,nativeWrite,firstLog,modWrite);
    if(ok){
        FILETIME now{};GetSystemTimeAsFileTime(&now);
        auto evidence=report_launch_fault::collect(svc::modDir(game),incident,firstLog,modWrite,nativeWrite,report_incident::ticks(now));
        if(!incident.time&&evidence.faultTime){incident.time=evidence.faultTime;incident.pid=evidence.faultPid;incident.phase="first graphics fault; render stage unverified";}
        ok=add("launch-fault-evidence.json",evidence.index);
        if(ok&&!evidence.fault.body.empty()){redact(evidence.fault.body,me);ok=add("gpu-first-fault.log",evidence.fault.body);}
        if(ok&&!evidence.trace.body.empty()){redact(evidence.trace.body,me);ok=add("gpu-startup-trace.json",evidence.trace.body);}
    }
    if(ok){
#ifdef GOTVR_TEST_STATE
        const auto local=win::join(win::exeDir(),L"report-incident-fixture"), common=win::join(local,L"ProgramData");
        ok=add("gpu-incident.json",report_incident::build(incident,nativeGameLogDir(),local,common,false));
        if(ok)ok=add("pipeline-caches.json",report_incident::cacheReport(game,win::join(local,L"Roaming")));
#else
        ok=add("gpu-incident.json",report_incident::build(incident,nativeGameLogDir(),
              report_incident::folder(FOLDERID_LocalAppData),report_incident::folder(FOLDERID_ProgramData)));
        if(ok)ok=add("pipeline-caches.json",report_incident::cacheReport(game,report_incident::folder(FOLDERID_RoamingAppData)));
#endif
        if(ok&&incident.time){
#ifdef GOTVR_TEST_STATE
            const auto dumpLocal=local;
            const auto dumpCommon=common;
#else
            const auto dumpLocal=report_incident::folder(FOLDERID_LocalAppData);
            const auto dumpCommon=report_incident::folder(FOLDERID_ProgramData);
#endif
            json::Writer summary;
            report_gpu_dump::collect(summary,incident.time,incident.pid,incident.tid,game,nativeGameLogDir(),dumpLocal,dumpCommon);
            ok=add("gpu-dump-evidence.json",summary.text());
        }
    }
    if (!cheekyLogs) out.notes.push_back("No Cheeky diagnostic logs found in the game companion folder or recent shared crash/startup logs.");
    if (!ofxrLogs) out.notes.push_back("No OFXR diagnostic logs found in the selected layer folder or recent fallback Logs folder. Logging may be disabled, or OFXR may not have started; absence does not prove success.");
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
        else r += "No crash note from GoTVRHost. The exit cause is unknown: the host may not have started or may have failed before writing it. This does not establish a normal exit.\r\n";
        if(incident.time) r+=(incident.reason.empty()?std::string("First graphics fault observed"):("Native renderer reported device removal "+incident.reason))+" at "+report_incident::utc(incident.time)+". Phase: "+incident.phase+". See gpu-incident.json for existing Windows evidence and its correlation limits.\r\n";
        const auto lines = crashLines(firstLog);
        if (!lines.empty()) { r += "\r\nCrash / freeze lines at the end of gotvr.log:\r\n"; for (auto &l : lines) r += l + "\r\n"; }
        r += "\r\nWhat the player wrote\r\n---------------------\r\n" + (description.empty() ? std::string("(nothing)") : description) + "\r\n";
        r += "\r\nSystem information\r\n------------------\r\nCPU, RAM, GPU/driver, registered OpenXR runtime/layers and component hashes are in system.json. This is a report-time snapshot; session logs establish what actually ran. No headset/runtime was launched to collect it.\r\n";
        r += "Companion and history logs are bounded to 4 MB each. report-files.json records their source, modification time and omissions. Shared companion logs may belong to another session. Existing logging settings were not changed.\r\n";
        if (includeSettings) r += "settings/game-graphics.json contains the current saved native graphics values. settings/history contains up to eight existing backups per kind (256 KB each). These are pre-write backups, not proof of a successful save/launch; compare them with session logs. No settings or backups were changed.\r\n";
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
