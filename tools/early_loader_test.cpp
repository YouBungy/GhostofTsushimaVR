// Early loader check: built as a stand-in GhostOfTsushima.exe that imports
// HID.DLL (mod/src/early_loader.c) statically, beside a stand-in xinput1_4.dll
// (this file with -DSTAND_IN_XINPUT). No game, headset, window or device.
#include <windows.h>
#include <hidsdi.h>
#include <cstdio>
#ifdef STAND_IN_XINPUT
static volatile LONG loadKind = 0, hooksReady = 0;
extern "C" __declspec(dllexport) LONG standInLoad() { return loadKind; }
extern "C" __declspec(dllexport) LONG standInHooksReady() { return hooksReady; }
static DWORD WINAPI worker(void *) {
    Sleep(300);   // GoTVR's worker installing its hooks
    InterlockedExchange(&hooksReady, 1);
    wchar_t name[64]; wsprintfW(name, L"Local\\GoTVR.HooksReady.%lu", GetCurrentProcessId());
    if (HANDLE e = OpenEventW(EVENT_MODIFY_STATE, FALSE, name)) { SetEvent(e); CloseHandle(e); }
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        loadKind = reserved ? -1 : 1;   // 1: a dynamic load, as the early loader does at the entry
        if (HANDLE t = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr)) CloseHandle(t);
    }
    return TRUE;
}
#else
// C++ static initialisers run inside the entry, after the loader's jump restored it.
static const bool loadedBeforeCode = GetModuleHandleW(L"xinput1_4.dll") != nullptr;
static LONG readyBeforeCode() {
    HMODULE x = GetModuleHandleW(L"xinput1_4.dll");
    auto f = x ? reinterpret_cast<LONG (*)()>(GetProcAddress(x, "standInHooksReady")) : nullptr;
    return f ? f() : -1;
}
static const LONG hooksReadyBeforeCode = readyBeforeCode();
static int fail(const char *what, int code) { std::printf("FAIL: %s\n", what); return code; }
int main() {
    // HID.DLL's calls reach the system copy, in every program.
    GUID g{}; HidD_GetHidGuid(&g);
    const GUID hid = {0x4D1E55B2, 0xF16F, 0x11CF, {0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}};
    if (memcmp(&g, &hid, sizeof g)) return fail("HidD_GetHidGuid was not forwarded to the system hid.dll", 6);
    HIDD_ATTRIBUTES a{}; a.Size = sizeof a;
    if (HidD_GetAttributes(INVALID_HANDLE_VALUE, &a)) return fail("HidD_GetAttributes on an invalid handle succeeded", 7);
    HMODULE h = GetModuleHandleW(L"HID.DLL");
    if (!h || !GetProcAddress(h, "GoTVREarlyLoader")) return fail("the early loader is not the HID.DLL in use", 8);
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const wchar_t *name = wcsrchr(exe, L'\\'); name = name ? name + 1 : exe;
    if (lstrcmpiW(name, L"GhostOfTsushima.exe")) {   // another program loading this folder's HID.DLL
        if (loadedBeforeCode || GetModuleHandleW(L"xinput1_4.dll")) return fail("the early loader loaded GoTVR into another program", 9);
        std::puts("EARLY LOADER CHECKS: PASS (another program: HID.DLL forwarded, GoTVR not loaded)"); return 0;
    }
    if (!loadedBeforeCode) return fail("xinput1_4.dll was not loaded before the program's own code", 2);
    if (hooksReadyBeforeCode != 1) return fail("the program's code ran before the stand-in reported its hooks ready (no handshake)", 10);
    HMODULE x = GetModuleHandleW(L"xinput1_4.dll");
    auto load = reinterpret_cast<LONG (*)()>(GetProcAddress(x, "standInLoad"));
    if (!load || load() != 1) return fail("the stand-in xinput1_4.dll was not loaded dynamically by the early loader", 3);
    wchar_t env[96]{}; GetEnvironmentVariableW(L"GOTVR_EARLY_LOADER", env, 96);
    if (lstrcmpW(env, L"entry")) return fail("GOTVR_EARLY_LOADER is not 'entry'", 4);
    wchar_t wait[96]{}; GetEnvironmentVariableW(L"GOTVR_EARLY_LOADER_WAIT", wait, 96);
    if (lstrcmpW(wait, L"signalled")) return fail("the early loader did not see the hook-ready signal", 11);
    // The game's later LoadLibrary by name gets the module already loaded.
    if (LoadLibraryW(L"xinput1_4.dll") != x) return fail("a later LoadLibrary returned another module", 5);
    std::puts("EARLY LOADER CHECKS: PASS (GoTVR's DLL loaded at the entry and the game held until its hooks were ready; HID.DLL forwarded)");
    return 0;
}
#endif
