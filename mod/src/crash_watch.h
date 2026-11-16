// How did the game end? GoTVRHost outlives the game by a moment: when the game is gone it asks this, and if the answer is "badly" it leaves a note
// (crash-session.json, beside the logs) and brings the GoTVR launcher back on its Report page, where one button packs the logs into a ZIP for a
// GitHub issue (launcher/src/report.h). Nothing here touches the game; it reads the game's exit code and the end of gotvr.log.
//
// "Badly" is one of:
//  1. the exit code is a Windows error status (0x80000000 and up: 0xC0000005 access violation, 0xC0000409 fail-fast, 0xC0000374 heap corruption,
//     0xE06D7363 an uncaught C++ exception ...) - not 0xC000013A, which is the console's Ctrl+C / close;
//  2. the mod's hang logger reported a freeze ("] HANG:") that never ended ("] HANG over") before the game was gone - closed by hand or by Windows;
//  3. the mod's crash logger wrote a fault ("] CRASH") in the log's last 15 seconds and the game did not end with exit code 0. A first-chance fault
//     the game handled earlier in a long session is not a crash, and a normal quit never has a fresh one.
// A plain quit (exit code 0, or any small code with a quiet log) is not reported.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#ifdef _WIN32
#include <windows.h>
#endif

namespace crash_watch {

struct Verdict { bool crashed = false; char reason[96] = {}; char summary[640] = {}; };

// the [tick] stamp a log line begins with; 0 if none
inline unsigned long long stampOf(const char *l, size_t n) {
    if (n < 3 || l[0] != '[') return 0; unsigned long long v = 0; size_t i = 1;
    for (; i < n && l[i] >= '0' && l[i] <= '9'; ++i) v = v * 10 + (unsigned long long)(l[i] - '0');
    return i > 1 && i < n && l[i] == ']' ? v : 0;
}
inline bool has(const char *l, size_t n, const char *w) { const size_t m = strlen(w); if (m > n) return false; for (size_t i = 0; i + m <= n; ++i) if (!memcmp(l + i, w, m)) return true; return false; }
inline void keep(char *to, size_t cap, const char *l, size_t n) { if (n > cap - 1) n = cap - 1; memcpy(to, l, n); to[n] = 0; for (size_t i = 0; i < n; ++i) if ((unsigned char)to[i] < 0x20) to[i] = ' '; }

// tail: the last bytes of gotvr.log (may begin in the middle of a line); exitKnown false when the exit code could not be read
inline Verdict judge(bool exitKnown, unsigned long exitCode, const char *tail, size_t n, unsigned long long windowMs = 15000) {
    Verdict v; const char *hang = nullptr, *crash = nullptr; size_t hangN = 0, crashN = 0; unsigned long long last = 0, crashAt = 0; bool hangOpen = false;
    for (size_t i = 0; tail && i < n;) {
        size_t e = i; while (e < n && tail[e] != '\n') ++e;
        size_t len = e - i; while (len && (tail[i + len - 1] == '\r' || tail[i + len - 1] == ' ')) --len;
        const char *l = tail + i; const unsigned long long st = stampOf(l, len); if (st) last = st;
        if (has(l, len, "] HANG over")) hangOpen = false;
        else if (has(l, len, "] HANG:")) { hangOpen = true; hang = l; hangN = len; }
        else if (has(l, len, "] CRASH") || (len >= 6 && !memcmp(l, "CRASH:", 6))) { crash = l; crashN = len; crashAt = st ? st : last; }
        i = e + 1;
    }
    const bool errorStatus = exitKnown && exitCode >= 0x80000000ul && exitCode != 0xC000013Aul;
    const bool freshCrash = crash && last >= crashAt && last - crashAt <= windowMs && !(exitKnown && exitCode == 0);
    if (errorStatus) {
        v.crashed = true; snprintf(v.reason, sizeof v.reason, "the game ended with an error code");
        if (freshCrash || (crash && last - crashAt <= 4 * windowMs)) keep(v.summary, sizeof v.summary, crash, crashN);
        else if (hangOpen) keep(v.summary, sizeof v.summary, hang, hangN);
        else snprintf(v.summary, sizeof v.summary, "Windows closed the game with status 0x%08lX. The log's end names no fault of its own.", exitCode);
    } else if (hangOpen) {
        v.crashed = true; snprintf(v.reason, sizeof v.reason, "the game stopped responding and was closed"); keep(v.summary, sizeof v.summary, hang, hangN);
    } else if (freshCrash) {
        v.crashed = true; snprintf(v.reason, sizeof v.reason, "a fault was logged just before the game ended"); keep(v.summary, sizeof v.summary, crash, crashN);
    }
    return v;
}

// a JSON string body: quotes, backslashes and control characters escaped
inline void jsonEscape(const char *s, char *out, size_t cap) {
    size_t o = 0;
    for (; *s && o + 7 < cap; ++s) { const unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = (char)c; }
        else if (c < 0x20) o += (size_t)snprintf(out + o, cap - o, "\\u%04x", c);
        else out[o++] = (char)c; }
    out[o] = 0;
}
// the note the launcher reads (launcher/src/report.h crashNote)
inline int note(char *out, size_t cap, const Verdict &v, const char *when, bool exitKnown, unsigned long exitCode, const char *host) {
    char r[200], s[1400], h[400], w[80], code[24] = ""; jsonEscape(v.reason, r, sizeof r); jsonEscape(v.summary, s, sizeof s); jsonEscape(host ? host : "", h, sizeof h); jsonEscape(when ? when : "", w, sizeof w);
    if (exitKnown) snprintf(code, sizeof code, "0x%08lX", exitCode);
    return snprintf(out, cap, "{\"schema\":1,\"when\":\"%s\",\"exitCode\":\"%s\",\"reason\":\"%s\",\"summary\":\"%s\",\"host\":\"%s\"}\r\n", w, code, r, s, h);
}

#ifdef _WIN32
// The whole of it, for GoTVRHost (and the test): dir = the folder with gotvr.log and gotvr.ini; game = the ended game's process handle;
// canQuery = that handle may read the exit code; localAppData = null for this user's own (the test passes a folder of its own).
// Returns 0 a normal end, 1 a crash with the launcher started, 2 a crash with the message shown (or due), 3 a crash with crash_report 0.
inline int ended(const wchar_t *dir, HANDLE game, bool canQuery, const char *hostVersion, void (*log)(const char *), bool allowMessage, const wchar_t *localAppData = nullptr) {
    wchar_t ini[MAX_PATH], notePath[MAX_PATH], lp[MAX_PATH]; swprintf(ini, MAX_PATH, L"%ls\\gotvr.ini", dir); swprintf(notePath, MAX_PATH, L"%ls\\crash-session.json", dir); swprintf(lp, MAX_PATH, L"%ls\\gotvr.log", dir);
    char line[900]; auto say = [&](const char *fmt, const char *a = "", unsigned long b = 0) { snprintf(line, sizeof line, fmt, a, b); if (log) log(line); };
    DWORD code = STILL_ACTIVE; const bool known = canQuery && game && GetExitCodeProcess(game, &code) && code != STILL_ACTIVE;
    const DWORD cap = 512 * 1024; char *tail = (char *)HeapAlloc(GetProcessHeap(), 0, cap); DWORD got = 0;   // (not a static: in an inline function it would sit in the exe file)
    {   HANDLE f = CreateFileW(lp, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f != INVALID_HANDLE_VALUE) { LARGE_INTEGER sz{}, at{}; if (GetFileSizeEx(f, &sz)) { at.QuadPart = sz.QuadPart > (LONGLONG)cap ? sz.QuadPart - (LONGLONG)cap : 0; if (tail && SetFilePointerEx(f, at, nullptr, FILE_BEGIN)) ReadFile(f, tail, cap, &got, nullptr); } CloseHandle(f); } }
    const Verdict v = judge(known, known ? code : 0, tail, tail ? got : 0); if (tail) HeapFree(GetProcessHeap(), 0, tail);
    if (known) { snprintf(line, sizeof line, "game ended: exit code 0x%08lX - %s", (unsigned long)code, v.crashed ? v.reason : "a normal end"); if (log) log(line); }
    else say("game ended: exit code not readable - %s", v.crashed ? v.reason : "a normal end as far as its log shows");
    if (!v.crashed) { DeleteFileW(notePath); return 0; }
    {   SYSTEMTIME st; GetLocalTime(&st); char when[48], host[64]; snprintf(when, sizeof when, "%04u-%02u-%02u %02u:%02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        snprintf(host, sizeof host, "%.60s", hostVersion ? hostVersion : ""); if (char *q = strstr(host, " (")) *q = 0;
        char text[4096]; const int n = note(text, sizeof text, v, when, known, known ? code : 0, host);
        HANDLE f = CreateFileW(notePath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f != INVALID_HANDLE_VALUE) { DWORD w = 0; if (n > 0) WriteFile(f, text, (DWORD)(n < (int)sizeof text ? n : (int)sizeof text - 1), &w, nullptr); CloseHandle(f); say("crash note written: %.700s", v.summary); }
        else say("crash note: cannot write crash-session.json (error %s%lu)", "", GetLastError()); }
    if (!GetPrivateProfileIntW(L"gotvr", L"crash_report", 1, ini)) { say("crash report: no window (crash_report 0)"); return 3; }
    wchar_t exe[MAX_PATH] = {};
    {   wchar_t lad[MAX_PATH] = {}, pth[MAX_PATH]; char u8[MAX_PATH * 3] = {}; DWORD r = 0;
        if (localAppData) { wcsncpy(lad, localAppData, MAX_PATH - 1); } else GetEnvironmentVariableW(L"LOCALAPPDATA", lad, MAX_PATH);
        if (lad[0]) { swprintf(pth, MAX_PATH, L"%ls\\GoTVR\\Launcher\\launcher-path.txt", lad);
            HANDLE f = CreateFileW(pth, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (f != INVALID_HANDLE_VALUE) { ReadFile(f, u8, sizeof u8 - 1, &r, nullptr); CloseHandle(f); u8[r] = 0; while (r && (u8[r - 1] == '\r' || u8[r - 1] == '\n' || u8[r - 1] == ' ')) u8[--r] = 0;
                if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, u8, -1, exe, MAX_PATH)) exe[0] = 0; } }
        const size_t n = wcslen(exe); const DWORD a = n > 4 ? GetFileAttributesW(exe) : INVALID_FILE_ATTRIBUTES;
        if (n <= 4 || _wcsicmp(exe + n - 4, L".exe") || a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY)) exe[0] = 0; }
    if (exe[0]) {
        wchar_t cmd[MAX_PATH + 32], cwd[MAX_PATH]; swprintf(cmd, MAX_PATH + 32, L"\"%ls\" --crash-report", exe); wcscpy(cwd, exe); if (wchar_t *s = wcsrchr(cwd, L'\\')) *s = 0;
        STARTUPINFOW si{}; si.cb = sizeof si; PROCESS_INFORMATION pi{};
        if (CreateProcessW(exe, cmd, nullptr, nullptr, FALSE, 0, nullptr, cwd, &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); say("crash report: the GoTVR launcher started on its Report page"); return 1; }
        say("crash report: the launcher could not be started (error %s%lu)", "", GetLastError()); }
    else say("crash report: no launcher path on this PC - a message instead");
    if (allowMessage) {
        wchar_t msg[MAX_PATH + 460]; swprintf(msg, MAX_PATH + 460, L"Ghost of Tsushima ended unexpectedly.\n\nThe logs of this session are in\n%ls\n\nTo report it: open the GoTVR launcher, choose \"Report a problem\" at the bottom, and press \"Create report ZIP\". Attach that ZIP to an issue on the mod's GitHub page.\n\nDo it before you have started the game two more times: each start replaces the oldest logs.", dir);
        MessageBoxW(nullptr, msg, L"GoTVR", MB_OK | MB_ICONWARNING | MB_SETFOREGROUND | MB_TOPMOST); }
    return 2;
}
#endif

inline bool selfTest() {
    auto J = [](bool known, unsigned long code, const char *t) { return judge(known, code, t, strlen(t)); };
    const char *quiet = "[1000] start\r\n[2000] SYNC/s: fine\r\n[3000] exit\r\n";
    const char *fault = "[1000] start\r\n[90000] CRASH (first chance - the game may still handle it): code c0000005 thread 7 at game+0x74e4f0 reading 0000000000000000\r\n[90500] last line\r\n";
    const char *oldFault = "[1000] CRASH (first chance - the game may still handle it): code c0000005 thread 7 at game+0x1\r\n[400000] SYNC/s: an hour later\r\n[401000] quit\r\n";
    const char *hang = "[1000] start\r\n[50000] HANG: GameTick has not run for 4000 ms (game thread 12)\r\n   thread 12 (GAME THREAD) at game+0x59eb30\r\n[51000] HANG BREAK: 1 item\r\n";
    const char *hangOver = "[1000] start\r\n[50000] HANG: GameTick has not run for 4000 ms\r\n[56000] HANG over: GameTick runs again after 6000 ms\r\n[90000] quit\r\n";
    bool ok = true;
    ok &= !J(true, 0, quiet).crashed && !J(false, 0, quiet).crashed && !J(true, 1, quiet).crashed && !J(true, 0xC000013Aul, quiet).crashed;   // plain quits, Ctrl+C
    { const Verdict v = J(true, 0xC0000005ul, quiet); ok &= v.crashed && strstr(v.summary, "0xC0000005") != nullptr; }                         // an error status with a quiet log
    { const Verdict v = J(true, 0xC0000005ul, fault); ok &= v.crashed && strstr(v.summary, "game+0x74e4f0") != nullptr && strstr(v.reason, "error code") != nullptr; }
    { const Verdict v = J(true, 1, fault); ok &= v.crashed && strstr(v.reason, "just before") != nullptr; }                                    // the game's own handler exits with 1 after the fault
    { const Verdict v = J(false, 0, fault); ok &= v.crashed; }                                                                                 // the exit code could not be read
    ok &= !J(true, 0, fault).crashed;                                                                                                          // a handled first-chance fault and a clean exit
    ok &= !J(true, 1, oldFault).crashed && !J(false, 0, oldFault).crashed;                                                                     // a fault long before the end
    { const Verdict v = J(true, 1, hang); ok &= v.crashed && strstr(v.reason, "stopped responding") != nullptr && strstr(v.summary, "HANG:") != nullptr; }
    ok &= !J(true, 0, hangOver).crashed && !J(true, 1, hangOver).crashed;                                                                      // a freeze that ended
    ok &= !judge(true, 0, nullptr, 0).crashed && judge(true, 0x80000003ul, nullptr, 0).crashed;                                                // no log at all
    { const char *cut = "E THREAD) at game+0x1\r\n[70000] CRASH: stack overflow (first chance)\r\n"; ok &= J(true, 2, cut).crashed; }          // a tail that starts mid-line; the raw crash line without a stamp of its own
    { char e[64]; jsonEscape("a\"b\\c\n", e, sizeof e); ok &= !strcmp(e, "a\\\"b\\\\c\\u000a"); }
    { Verdict v = J(true, 0xC0000005ul, fault); char n[2400]; const int len = note(n, sizeof n, v, "2026-11-15 22:31:05", true, 0xC0000005ul, "GoTVRHost \"test\"");
      ok &= len > 0 && strstr(n, "\"exitCode\":\"0xC0000005\"") != nullptr && strstr(n, "\"when\":\"2026-11-15 22:31:05\"") != nullptr && strstr(n, "GoTVRHost \\\"test\\\"") != nullptr && n[0] == '{'; }
    { char big[4000]; memset(big, 'x', sizeof big); memcpy(big, "[5] CRASH ", 10); big[sizeof big - 1] = 0; const Verdict v = J(false, 0, big); ok &= v.crashed && strlen(v.summary) < sizeof v.summary; }
    return ok;
}

} // namespace crash_watch
