// crash_watch.h: the decision (any platform) and, on Windows, the whole path against a folder of its own - a real child process that ends with
// a chosen exit code, the note written, the "launcher" started with --crash-report (this same exe, which then leaves a marker).
#include "../mod/src/crash_watch.h"
#include <cstdio>
#include <string>
#ifdef _WIN32
static std::wstring g_dir;
static std::string logged;
static void put(const std::wstring &p, const std::string &d) { HANDLE f = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); DWORD w; WriteFile(f, d.data(), (DWORD)d.size(), &w, nullptr); CloseHandle(f); }
static std::string get(const std::wstring &p) { std::string d; HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return "<none>"; char b[4096]; DWORD r; while (ReadFile(f, b, sizeof b, &r, nullptr) && r) d.append(b, r); CloseHandle(f); return d; }
static HANDLE child(const wchar_t *self, unsigned long code) {   // a "game" that ends with this exit code
    wchar_t cmd[600]; swprintf(cmd, 600, L"\"%ls\" --exit %lu", self, code); STARTUPINFOW si{}; si.cb = sizeof si; PROCESS_INFORMATION pi{};
    if (!CreateProcessW(self, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return nullptr;
    CloseHandle(pi.hThread); WaitForSingleObject(pi.hProcess, 20000); return pi.hProcess;
}
static bool windowsPath(const wchar_t *self) {
    wchar_t tmp[MAX_PATH]; GetModuleFileNameW(nullptr, tmp, MAX_PATH); if (wchar_t *s = wcsrchr(tmp, L'\\')) *s = 0;
    const std::wstring root = std::wstring(tmp) + L"\\cwtest", dir = root + L"\\GoTVR", lad = root + L"\\appdata", lstate = lad + L"\\GoTVR\\Launcher", marker = root + L"\\launched.txt";
    for (auto &d : {root, dir, lad, lad + L"\\GoTVR", lstate}) CreateDirectoryW(d.c_str(), nullptr);
    DeleteFileW(marker.c_str()); DeleteFileW((dir + L"\\crash-session.json").c_str()); DeleteFileW((lstate + L"\\launcher-path.txt").c_str());
    put(dir + L"\\gotvr.ini", "[gotvr]\r\nxr=4\r\n");
    const auto log = [](const char *m) { logged += m; logged += "\n"; };
    bool ok = true; auto expect = [&](bool c, const char *what) { if (!c) { printf("   FAIL: %s\n", what); ok = false; } };
    // 1 a clean quit: no note, and an old one is removed
    put(dir + L"\\gotvr.log", "[1000] start\r\n[2000] quit\r\n"); put(dir + L"\\crash-session.json", "{\"old\":1}");
    { HANDLE g = child(self, 0); expect(g != nullptr, "the child process starts"); expect(crash_watch::ended(dir.c_str(), g, true, "GoTVRHost test (notes)", log, false, lad.c_str()) == 0, "exit code 0 with a quiet log = a normal end"); CloseHandle(g); }
    expect(get(dir + L"\\crash-session.json") == "<none>", "a normal end removes the old note");
    // 2 an access-violation exit code, no launcher known: the note, and the message is due (not shown in the test)
    { HANDLE g = child(self, 0xC0000005ul); logged.clear(); expect(crash_watch::ended(dir.c_str(), g, true, "GoTVRHost test (notes)", log, false, lad.c_str()) == 2, "0xC0000005 without a launcher = the message"); CloseHandle(g); }
    { const std::string n = get(dir + L"\\crash-session.json"); expect(n.find("\"exitCode\":\"0xC0000005\"") != std::string::npos && n.find("\"host\":\"GoTVRHost test\"") != std::string::npos && n.find("error code") != std::string::npos, "the note names the exit code and the host"); }
    expect(logged.find("exit code 0xC0000005") != std::string::npos && logged.find("no launcher path") != std::string::npos, "the host log says what happened");
    // 3 the launcher is known: started with --crash-report
    { std::string u8; char b[MAX_PATH * 3]; WideCharToMultiByte(CP_UTF8, 0, self, -1, b, sizeof b, nullptr, nullptr); u8 = b; put(lstate + L"\\launcher-path.txt", u8 + "\r\n"); }
    put(dir + L"\\gotvr.log", "[1000] start\r\n[90000] CRASH (first chance - the game may still handle it): code c0000005 thread 7 at game+0x74e4f0 reading 0000000000000000\r\n[90400] end\r\n");
    { HANDLE g = child(self, 1); expect(crash_watch::ended(dir.c_str(), g, true, "GoTVRHost test", log, false, lad.c_str()) == 1, "a fresh fault line and exit code 1 = a crash, the launcher started"); CloseHandle(g); }
    for (int i = 0; i < 100 && get(marker) == "<none>"; ++i) Sleep(100);
    expect(get(marker) == "--crash-report", "the launcher was started with --crash-report");
    expect(get(dir + L"\\crash-session.json").find("game+0x74e4f0") != std::string::npos, "the note carries the fault line");
    // 4 the exit code cannot be read: the log decides
    { HANDLE g = child(self, 0xC0000005ul); put(dir + L"\\gotvr.log", "[1000] start\r\n[2000] quit\r\n"); expect(crash_watch::ended(dir.c_str(), g, false, "h", log, false, lad.c_str()) == 0, "no exit code and a quiet log = a normal end"); CloseHandle(g); }
    // 5 crash_report 0: the note, nothing started
    put(dir + L"\\gotvr.ini", "[gotvr]\r\ncrash_report=0\r\n"); DeleteFileW(marker.c_str());
    { HANDLE g = child(self, 0xC0000409ul); expect(crash_watch::ended(dir.c_str(), g, true, "h", log, false, lad.c_str()) == 3, "crash_report 0 = the note only"); CloseHandle(g); Sleep(400); }
    expect(get(marker) == "<none>" && get(dir + L"\\crash-session.json").find("0xC0000409") != std::string::npos, "nothing was started, the note is there");
    // 6 a launcher path that is not an exe, or gone: the message
    put(dir + L"\\gotvr.ini", "[gotvr]\r\n"); put(lstate + L"\\launcher-path.txt", "C:\\nowhere\\GoTVRLauncher.exe");
    { HANDLE g = child(self, 0xC0000005ul); expect(crash_watch::ended(dir.c_str(), g, true, "h", log, false, lad.c_str()) == 2, "a launcher that is gone = the message"); CloseHandle(g); }
    put(lstate + L"\\launcher-path.txt", "C:\\windows\\system32\\cmd.bat");
    { HANDLE g = child(self, 0xC0000005ul); expect(crash_watch::ended(dir.c_str(), g, true, "h", log, false, lad.c_str()) == 2, "a path that is not an .exe is never started"); CloseHandle(g); }
    return ok;
}
int main() {
    const wchar_t *cl = GetCommandLineW();   // (plain main: the test loop links without -municode)
    if (const wchar_t *e = wcsstr(cl, L" --exit ")) return (int)wcstoul(e + 8, nullptr, 10);
    if (wcsstr(cl, L" --crash-report")) {   // standing in for the launcher
        wchar_t tmp[MAX_PATH]; GetModuleFileNameW(nullptr, tmp, MAX_PATH); if (wchar_t *s = wcsrchr(tmp, L'\\')) *s = 0; put(std::wstring(tmp) + L"\\cwtest\\launched.txt", "--crash-report"); return 0; }
    wchar_t self[MAX_PATH]; GetModuleFileNameW(nullptr, self, MAX_PATH);
    const bool a = crash_watch::selfTest(), b = windowsPath(self);
#else
int main() {
    const bool a = crash_watch::selfTest(), b = true;
#endif
    std::printf("crash watch (an error exit code, a freeze that never ended, a fault in the last seconds = a crash; a plain quit, a handled fault, an old fault, Ctrl+C = not; the note, the launcher start): %s\n", a && b ? "PASS" : "FAIL");
    return a && b ? 0 : 1;
}
