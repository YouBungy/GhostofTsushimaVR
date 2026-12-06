#pragma once
// Settings vault: a copy of each profile's gotvr.ini outside the game folder.
//
// 25 Nov (Liam): his GoTVR folder was recreated - no gotvr.ini, no logs, no log
// history - and the mod wrote a fresh default gotvr.ini: every calibration
// (sword joint, capture and draw rotation, head rig, grab radii, learned sounds)
// was gone and he could not grab the sword. Anything inside the game folder goes
// with it (uninstall, a deleted folder, a reinstall), so the copy lives in
// %LOCALAPPDATA%\GoTVR\settings-vault\<profile folder name>\:
//   gotvr.ini          the latest copy, refreshed at every start the ini exists
//   history\gotvr-<stamp>.ini  every copy it replaced (never deleted)
// When gotvr.ini is missing at start, the latest copy is put back. With no copy,
// the accepted profile (launcher/ui/defaults/owner-defaults.ini, embedded byte for
// byte) is written - the same file the launcher installs - never the mod's own
// bare template. Keys missing from an existing gotvr.ini are added from the
// accepted profile (his values are never changed). Nothing is ever deleted.
#include <windows.h>
#include <cwchar>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include "owner_defaults_ini.h"
namespace settings_vault {
static wchar_t restoredAtLoad[MAX_PATH];   // set when DllMain's early read put the copy back (logged by loadConfig)
static std::wstring folder(const wchar_t *profileDir) {
    wchar_t base[MAX_PATH]{}; const DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH);
    if (!n || n >= MAX_PATH || !profileDir) return {};
    const wchar_t *leaf = wcsrchr(profileDir, L'\\'); leaf = leaf ? leaf + 1 : profileDir;
    if (!*leaf) return {};
    return std::wstring(base) + L"\\GoTVR\\settings-vault\\" + leaf;
}
static bool readAll(const std::wstring &p, std::string &out) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{}; bool ok = GetFileSizeEx(h, &sz) && sz.QuadPart >= 0 && sz.QuadPart < (16 << 20);
    if (ok) { out.resize(size_t(sz.QuadPart)); DWORD r = 0; ok = out.empty() || (ReadFile(h, &out[0], DWORD(out.size()), &r, nullptr) && r == out.size()); }
    CloseHandle(h); return ok;
}
// Write through a temporary file in the same folder, then replace: a crash never leaves half a file.
static bool writeAtomic(const std::wstring &p, const std::string &data) {
    const std::wstring tmp = p + L".vault-new";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0; const bool ok = (data.empty() || (WriteFile(h, data.data(), DWORD(data.size()), &w, nullptr) && w == data.size())) && FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok || !MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) { DeleteFileW(tmp.c_str()); return false; }
    return true;
}
static void makeDirs(const std::wstring &d) {
    for (size_t i = 3; i <= d.size(); ++i) if (i == d.size() || d[i] == L'\\') CreateDirectoryW(d.substr(0, i).c_str(), nullptr);
}
// gotvr.ini is missing: put the vault's latest copy back. 1 restored, 0 no copy, -1 the copy could not be written.
static int restoreIfMissing(const wchar_t *ini, const wchar_t *profileDir, std::wstring &from) {
    if (GetFileAttributesW(ini) != INVALID_FILE_ATTRIBUTES) return 0;
    const std::wstring v = folder(profileDir); if (v.empty()) return 0;
    from = v + L"\\gotvr.ini"; std::string data;
    if (!readAll(from, data) || data.empty()) return 0;
    return writeAtomic(ini, data) ? 1 : -1;
}
// gotvr.ini exists: refresh the vault's copy (unchanged = nothing written); the copy it replaces goes to history.
static bool keep(const wchar_t *ini, const wchar_t *profileDir, std::wstring &where) {
    const std::wstring v = folder(profileDir); if (v.empty()) return false;
    std::string now, was; if (!readAll(ini, now) || now.empty()) return false;
    where = v + L"\\gotvr.ini"; makeDirs(v);
    if (readAll(where, was) && was == now) return true;
    if (!was.empty()) {
        const std::wstring hist = v + L"\\history"; makeDirs(hist);
        SYSTEMTIME t; GetLocalTime(&t); wchar_t name[64];
        swprintf(name, 64, L"\\gotvr-%04u%02u%02u-%02u%02u%02u-%lu.ini", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, GetCurrentProcessId());
        writeAtomic(hist + name, was);   // INI backups are never deleted
    }
    return writeAtomic(where, now);
}
// gotvr.ini missing: the vault's copy back (1); with no copy, the accepted profile (2). 0 = it exists, -1 = could not write.
static int ensure(const wchar_t *ini, const wchar_t *profileDir, std::wstring &from) {
    if (GetFileAttributesW(ini) != INVALID_FILE_ATTRIBUTES) return 0;
    const int r = restoreIfMissing(ini, profileDir, from); if (r != 0) return r;
    makeDirs(profileDir); from = L"the accepted profile (owner-defaults.ini, built in)";
    return writeAtomic(ini, std::string((const char *)kOwnerDefaultsIni, kOwnerDefaultsLen)) ? 2 : -1;
}
// The keys of an INI text, per section, the way GetPrivateProfileString finds them (case-insensitive, first wins).
struct Line { std::string sec, key, val; };
static std::string low(std::string s) { for (auto &c : s) c = (char)tolower((unsigned char)c); return s; }
static std::string trim(const std::string &s) { size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r"); return a == std::string::npos ? std::string() : s.substr(a, b - a + 1); }
static std::vector<Line> parse(const std::string &text) {
    std::vector<Line> out; std::string sec; size_t i = 0;
    while (i <= text.size()) {
        size_t e = text.find('\n', i); if (e == std::string::npos) e = text.size();
        const std::string l = trim(text.substr(i, e - i)); i = e + 1;
        if (l.empty() || l[0] == ';' || l[0] == '#') continue;
        if (l[0] == '[') { const size_t c = l.find(']'); sec = low(trim(l.substr(1, c == std::string::npos ? std::string::npos : c - 1))); continue; }
        const size_t q = l.find('='); if (q == std::string::npos) continue;
        out.push_back({sec, trim(l.substr(0, q)), trim(l.substr(q + 1))});
        if (e >= text.size()) break;
    }
    return out;
}
// Keys the accepted profile has and gotvr.ini lacks are added at the end of their section (a missing section is
// appended). Nothing already in the file changes. Returns the number added (-1: could not write); names lists them.
static int fillMissing(const wchar_t *ini, std::string &names) {
    std::string text; if (!readAll(ini, text) || text.empty()) return 0;
    const std::vector<Line> have = parse(text), acc = parse(std::string((const char *)kOwnerDefaultsIni, kOwnerDefaultsLen));
    std::vector<std::pair<std::string, std::string>> seen; for (auto &h : have) seen.push_back({h.sec, low(h.key)});
    auto has = [&](const std::string &sec, const std::string &k) { for (auto &x : seen) if (x.first == sec && x.second == k) return true; return false; };
    std::vector<std::string> order; std::vector<std::string> add;   // per section, the lines to add
    int n = 0;
    for (auto &a : acc) {
        if (has(a.sec, low(a.key))) continue;
        seen.push_back({a.sec, low(a.key)});
        size_t s = 0; for (; s < order.size() && order[s] != a.sec; ++s) {}
        if (s == order.size()) { order.push_back(a.sec); add.push_back(std::string()); }
        add[s] += a.key + "=" + a.val + "\r\n"; ++n;
        if (names.size() < 600) names += (names.empty() ? "" : ", ") + a.key;
    }
    if (!n) return 0;
    const std::string nl = text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    for (size_t s = 0; s < order.size(); ++s) {
        std::string lines = add[s]; if (nl == "\n") { std::string t; for (char c : lines) if (c != '\r') t += c; lines = t; }
        // find the section header, then the next header after it
        size_t at = std::string::npos, i = 0; std::string cur;
        while (i < text.size()) {
            size_t e = text.find('\n', i); const size_t end = e == std::string::npos ? text.size() : e + 1;
            const std::string l = trim(text.substr(i, end - i));
            if (!l.empty() && l[0] == '[') {
                const size_t c = l.find(']'); const std::string name = low(trim(l.substr(1, c == std::string::npos ? std::string::npos : c - 1)));
                if (cur == order[s] && at == std::string::npos) at = i;   // the next header: insert before it
                cur = name;
            }
            i = end;
        }
        const bool found = [&] { for (auto &h : have) if (h.sec == order[s]) return true; std::string c; size_t j = 0;
            while (j < text.size()) { size_t e = text.find('\n', j); const size_t end = e == std::string::npos ? text.size() : e + 1; const std::string l = trim(text.substr(j, end - j));
                if (!l.empty() && l[0] == '[') { const size_t c2 = l.find(']'); if (low(trim(l.substr(1, c2 == std::string::npos ? std::string::npos : c2 - 1))) == order[s]) return true; } j = end; }
            return false; }();
        if (!found) { if (!text.empty() && text.back() != '\n') text += nl; text += "[" + order[s] + "]" + nl + lines; continue; }
        if (at == std::string::npos) { if (!text.empty() && text.back() != '\n') text += nl; text += lines; }
        else text.insert(at, lines);
    }
    return writeAtomic(ini, text) ? n : -1;
}
}
