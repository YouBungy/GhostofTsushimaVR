#include <windows.h>
#include <stdio.h>
// Load only the self-test DLL. No game executable, hooks, OpenXR session or simulator.
int main(void) {
    HMODULE dll = LoadLibraryW(L".\\gotvr_selftest.dll");
    if (!dll) { printf("Test DLL load failed: %lu\n", GetLastError()); return 2; }
    int (*run)(void) = (int (*)(void))GetProcAddress(dll, "GoTVR_CombatChecks");
    if (!run) { puts("Combat checks export missing"); return 2; }
    int result = run();
    printf("Focused combat checks: %s (see combatchecks.log)\n", result ? "FAIL" : "PASS");
    FreeLibrary(dll);
    return result;
}
