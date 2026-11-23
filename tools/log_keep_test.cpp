// Log history names and trimming (log_keep.h). The file moves themselves are Win32 calls and are not run here.
#ifdef _WIN32
#include <windows.h>
#endif
#include "log_keep.h"
#include <cstdio>
#include <cstring>
static int fails = 0; static void c(bool ok, const char *what) { if (!ok) { fails++; printf("FAIL %s\n", what); } }
int main() {
    using namespace log_keep;
    c(stamped(L"gotvr-20261122-211851.log", L"gotvr"), "a stamped gotvr log");
    c(stamped(L"host-20261122-211851.log", L"host"), "a stamped host log");
    c(!stamped(L"gotvr.log", L"gotvr") && !stamped(L"gotvr.prev.log", L"gotvr"), "the two live logs are never history files");
    c(!stamped(L"gotvr-20261122-211851.txt", L"gotvr") && !stamped(L"gotvr-2026112-2118510.log", L"gotvr") && !stamped(L"gotvr-20261122_211851.log", L"gotvr"), "other shapes are not touched");
    c(!stamped(L"gotvr-2026112a-211851.log", L"gotvr") && !stamped(L"gotvr-20261122-211851.log.bak", L"gotvr"), "letters / another ending are not touched");
    c(!stamped(L"host-20261122-211851.log", L"gotvr") && !stamped(L"gotvr-notes-20261122-211851.log", L"gotvr"), "another base is not touched");
    c(!stamped(nullptr, L"gotvr") && !stamped(L"gotvr-20261122-211851.log", nullptr), "no name");
    c(surplus(0, 8) == 0 && surplus(8, 8) == 0 && surplus(9, 8) == 1 && surplus(30, 8) == 22 && surplus(5, 0) == 5 && surplus(5, -1) == 0, "only what is beyond the count goes");
    wchar_t n[4][80] = {L"gotvr-20261122-221400.log", L"gotvr-20261121-090000.log", L"gotvr-20261122-211851.log", L"gotvr-20251231-235959.log"};
    qsort(n, 4, sizeof n[0], cmpName);
    c(!wcscmp(n[0], L"gotvr-20251231-235959.log") && !wcscmp(n[1], L"gotvr-20261121-090000.log") && !wcscmp(n[3], L"gotvr-20261122-221400.log"), "the names sort oldest first");
    if (!fails) printf("Log history: only stamped files are history, the oldest go first, the live logs are never touched PASS\n");
    return fails ? 1 : 0;
}
