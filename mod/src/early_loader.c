// GoTVR early loader, installed as HID.DLL beside GhostOfTsushima.exe.
//
// Why: the game loads xinput1_4.dll (GoTVR) itself, on demand. On some PCs it
// does so only after it has created its D3D12 device and swapchain, so GoTVR
// misses swapchain creation and the headset size (Liam, 25 Nov: no
// SC_ComputeSizes call and no DXGI creation in four runs, with and without
// Streamline). VR Modding Playbook ch07 ("Attach versus launch injection"):
// creation-time hooks must be installed before creation runs, and an async
// hook-install worker needs a hook-ready handshake (BioshockVR).
//
// Which file: the game imports HID.DLL, WINMM.dll and VERSION.dll statically.
// version.dll and winmm.dll are Ultimate ASI Loader's usual names and an
// existing Ghost of Tsushima mod already ships a version.dll proxy; HID.DLL is
// uncontended (Playbook ch18, "Proxy the DLL nobody else wants").
//
// What it does: every HID.DLL export jumps to the system hid.dll. At load it
// puts a jump on the game's entry point. That entry runs once, after every
// statically imported DLL has initialised and outside the loader lock. There it
// restores the entry's bytes, loads GoTVR's xinput1_4.dll from the game folder
// (the game's later LoadLibrary gets the same module) and waits, bounded, until
// GoTVR reports its creation hooks installed. Then the game continues. In any
// other program it only forwards.
#include <windows.h>

// The system hid.dll's exports (Windows 10/11; tools/build_early_loader_check.py
// fails on Windows if the system copy has one this list lacks - it found
// HidP_GetVersionInternal, undocumented, on the owner's Windows 11, 25 Nov).
#define HID_EXPORTS(X) \
    X(0, HidD_FlushQueue) X(1, HidD_FreePreparsedData) X(2, HidD_GetAttributes) X(3, HidD_GetConfiguration) \
    X(4, HidD_GetFeature) X(5, HidD_GetHidGuid) X(6, HidD_GetIndexedString) X(7, HidD_GetInputReport) \
    X(8, HidD_GetManufacturerString) X(9, HidD_GetMsGenreDescriptor) X(10, HidD_GetNumInputBuffers) \
    X(11, HidD_GetPhysicalDescriptor) X(12, HidD_GetPreparsedData) X(13, HidD_GetProductString) \
    X(14, HidD_GetSerialNumberString) X(15, HidD_Hello) X(16, HidD_SetConfiguration) X(17, HidD_SetFeature) \
    X(18, HidD_SetNumInputBuffers) X(19, HidD_SetOutputReport) X(20, HidP_GetButtonArray) X(21, HidP_GetButtonCaps) \
    X(22, HidP_GetCaps) X(23, HidP_GetData) X(24, HidP_GetExtendedAttributes) X(25, HidP_GetLinkCollectionNodes) \
    X(26, HidP_GetScaledUsageValue) X(27, HidP_GetSpecificButtonCaps) X(28, HidP_GetSpecificValueCaps) \
    X(29, HidP_GetUsageValue) X(30, HidP_GetUsageValueArray) X(31, HidP_GetUsages) X(32, HidP_GetUsagesEx) \
    X(33, HidP_GetValueCaps) X(34, HidP_InitializeReportForID) X(35, HidP_MaxDataListLength) \
    X(36, HidP_MaxUsageListLength) X(37, HidP_SetButtonArray) X(38, HidP_SetData) X(39, HidP_SetScaledUsageValue) \
    X(40, HidP_SetUsageValue) X(41, HidP_SetUsageValueArray) X(42, HidP_SetUsages) \
    X(43, HidP_TranslateUsagesToI8042ScanCodes) X(44, HidP_UnsetUsages) X(45, HidP_UsageListDifference) \
    X(46, HidP_GetVersionInternal)
#define HID_COUNT 47

// Signature-free forwarding: each export is one indirect jump through its slot,
// so arguments and return values pass untouched. A slot the system copy lacks
// points at `unavailable` (HIDP_STATUS_NOT_IMPLEMENTED / FALSE).
void *gotvr_hid_slots[HID_COUNT];
const char *const gotvr_hid_names[HID_COUNT] = {
#define NAME(i, n) #n,
    HID_EXPORTS(NAME)
#undef NAME
};
#define STUB(i, n) __asm__(".text\n.globl gotvr_fwd_" #n "\ngotvr_fwd_" #n ":\n    jmp *gotvr_hid_slots+8*" #i "(%rip)\n");
HID_EXPORTS(STUB)
#undef STUB
static LONG_PTR unavailable(void) { SetLastError(ERROR_PROC_NOT_FOUND); return 0; }

// Exported (early_loader_hid.def); the uninstaller identifies this file by its text (launcher/src/uninstall.h).
const wchar_t GoTVREarlyLoader[] = L"GoTVR early loader for GoTVRHost.exe";

static HMODULE self;
static unsigned char *entry;
static unsigned char saved[16];

typedef int (WINAPI *Entry)(void *);
static int WINAPI entryHook(void *arg) {
    DWORD old;
    if (VirtualProtect(entry, sizeof saved, PAGE_EXECUTE_READWRITE, &old)) {
        memcpy(entry, saved, sizeof saved);
        VirtualProtect(entry, sizeof saved, old, &old);
        FlushInstructionCache(GetCurrentProcess(), entry, sizeof saved);
    }
    wchar_t dir[MAX_PATH]; DWORD n = GetModuleFileNameW(self, dir, MAX_PATH);
    while (n && dir[n - 1] != L'\\') --n;
    if (n && n < MAX_PATH - 20) {
        lstrcpyW(dir + n, L"xinput1_4.dll");
        if (GetFileAttributesW(dir) != INVALID_FILE_ATTRIBUTES) {
            // Hook-ready handshake: GoTVR's worker sets this once its creation hooks are enabled
            // (or when it stops early). Bounded, so a GoTVR that never answers cannot hold the game.
            wchar_t name[64]; wsprintfW(name, L"Local\\GoTVR.HooksReady.%lu", GetCurrentProcessId());
            HANDLE ready = CreateEventW(NULL, TRUE, FALSE, name);
            SetEnvironmentVariableW(L"GOTVR_EARLY_LOADER", L"entry");
            if (LoadLibraryW(dir)) {
                if (ready) {
                    const DWORD w = WaitForSingleObject(ready, 15000);
                    SetEnvironmentVariableW(L"GOTVR_EARLY_LOADER_WAIT", w == WAIT_OBJECT_0 ? L"signalled" : L"timed out after 15 s");
                }
            } else {
                wchar_t why[64]; wsprintfW(why, L"load failed %lu", GetLastError()); SetEnvironmentVariableW(L"GOTVR_EARLY_LOADER", why);
            }
            if (ready) CloseHandle(ready);
        }
    }
    return ((Entry)entry)(arg);
}

static void armEntry(void) {
    unsigned char *base = (unsigned char *)GetModuleHandleW(NULL);
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    if (!base || dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC || !nt->OptionalHeader.AddressOfEntryPoint) return;
    // Only the game: another process that loads this folder's HID.DLL is only forwarded.
    wchar_t exe[MAX_PATH]; DWORD n = GetModuleFileNameW(NULL, exe, MAX_PATH); if (!n || n >= MAX_PATH) return;
    const wchar_t *name = exe + n; while (name > exe && name[-1] != L'\\') --name;
    if (lstrcmpiW(name, L"GhostOfTsushima.exe")) return;
    entry = base + nt->OptionalHeader.AddressOfEntryPoint;
    memcpy(saved, entry, sizeof saved);
    unsigned char jump[16] = {0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0, 0xCC, 0xCC, 0xCC, 0xCC}; // mov rax, imm64; jmp rax
    const ULONG_PTR target = (ULONG_PTR)entryHook; memcpy(jump + 2, &target, sizeof target);
    DWORD old;
    if (!VirtualProtect(entry, sizeof jump, PAGE_EXECUTE_READWRITE, &old)) return;
    memcpy(entry, jump, sizeof jump);
    VirtualProtect(entry, sizeof jump, old, &old);
    FlushInstructionCache(GetCurrentProcess(), entry, sizeof jump);
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        self = h; DisableThreadLibraryCalls(h);
        // The system copy, by full path (this folder's HID.DLL is this file). A proxy loads its original here.
        wchar_t path[MAX_PATH]; UINT n = GetSystemDirectoryW(path, MAX_PATH - 16);
        HMODULE sys = (n && n < MAX_PATH - 16) ? (lstrcpyW(path + n, L"\\hid.dll"), LoadLibraryW(path)) : NULL;
        for (int i = 0; i < HID_COUNT; ++i) {
            FARPROC f = sys ? GetProcAddress(sys, gotvr_hid_names[i]) : NULL;
            gotvr_hid_slots[i] = f ? (void *)f : (void *)unavailable;
        }
        // Only while the process starts (a static import): the entry has not run yet.
        if (reserved) armEntry();
    }
    return TRUE;
}
