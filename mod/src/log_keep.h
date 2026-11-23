#pragma once
// 22 Nov (owner: "Yes, keep the last ten."): the mod kept two logs - gotvr.log and gotvr.prev.log - so the log of a run was gone
// after two more starts. On 22 Nov the 21:18 run's log (the regular enemies, the horse choice, the first Khotun fight) was pushed
// out by the 22:14 run and a flat capture run before anyone had read it for those things.
// Now: at each start the log that is about to be overwritten (gotvr.prev.log) is MOVED to <profile>\log-history\ under the time it
// was last written (gotvr-YYYYMMDD-HHMMSS.log), and the oldest files of that name there are removed beyond `keep` (8): gotvr.log +
// gotvr.prev.log + 8 = the last ten runs. The host's host.prev.log is treated the same way at the same moment (the host itself
// then moves host.log to host.prev.log as before), so each kept run has its host log beside it, matched by time.
// gotvr.log / gotvr.prev.log / host.log / host.prev.log themselves are named and written exactly as before.
// Only files named <base>-YYYYMMDD-HHMMSS.log inside log-history are ever removed. log_history (gotvr.ini, read only): 8; 0 = off.
#include <cwchar>
#include <cstdlib>
namespace log_keep {
// <base>-YYYYMMDD-HHMMSS.log, nothing else
inline bool stamped(const wchar_t *name, const wchar_t *base) {
    if (!name || !base) return false; const size_t nb = wcslen(base), n = wcslen(name);
    if (n != nb + 1 + 8 + 1 + 6 + 4 || wcsncmp(name, base, nb) != 0 || name[nb] != L'-' || name[nb + 9] != L'-' || wcscmp(name + n - 4, L".log") != 0) return false;
    for (size_t i = nb + 1; i < n - 4; i++) { if (i == nb + 9) continue; if (name[i] < L'0' || name[i] > L'9') return false; }
    return true; }
// how many of n stamped files go (the oldest ones: the names sort by time)
inline int surplus(int n, int keep) { return keep < 0 ? 0 : n > keep ? n - keep : 0; }
inline int cmpName(const void *a, const void *b) { return wcscmp((const wchar_t *)a, (const wchar_t *)b); }
#ifdef _WIN32
struct Result { int moved = 0, removed = 0, kept = 0; wchar_t name[80] = L""; };
// move <dir>\<file> into the history under its own last-write time; never replaces a file already there
inline bool archive(const wchar_t *dir, const wchar_t *file, const wchar_t *base, wchar_t *nameOut, size_t nameCap) {
    wchar_t src[MAX_PATH], hd[MAX_PATH], nm[80], dst[MAX_PATH]; swprintf(src, MAX_PATH, L"%ls\\%ls", dir, file);
    WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExW(src, GetFileExInfoStandard, &a) || (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return false;
    FILETIME lf; SYSTEMTIME st; if (!FileTimeToLocalFileTime(&a.ftLastWriteTime, &lf) || !FileTimeToSystemTime(&lf, &st)) return false;
    swprintf(hd, MAX_PATH, L"%ls\\log-history", dir); CreateDirectoryW(hd, nullptr);
    swprintf(nm, 80, L"%ls-%04u%02u%02u-%02u%02u%02u.log", base, (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay, (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond);
    if (!stamped(nm, base)) return false; swprintf(dst, MAX_PATH, L"%ls\\%ls", hd, nm);
    if (!MoveFileExW(src, dst, 0)) return false;   // the same second twice / no rights: the file stays where it was, as before
    if (nameOut && nameCap) { wcsncpy(nameOut, nm, nameCap - 1); nameOut[nameCap - 1] = 0; } return true; }
// remove the oldest stamped files of this base beyond keep; returns how many are left
inline int prune(const wchar_t *dir, const wchar_t *base, int keep, int *removed) {
    static wchar_t names[256][80]; int n = 0; wchar_t pat[MAX_PATH]; swprintf(pat, MAX_PATH, L"%ls\\log-history\\%ls-*.log", dir, base);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd); if (h == INVALID_HANDLE_VALUE) return 0;
    do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && stamped(fd.cFileName, base) && n < 256) { wcsncpy(names[n], fd.cFileName, 79); names[n][79] = 0; n++; } } while (FindNextFileW(h, &fd));
    FindClose(h); qsort(names, (size_t)n, sizeof names[0], cmpName); const int go = surplus(n, keep); int done = 0;
    for (int i = 0; i < go; i++) { wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\log-history\\%ls", dir, names[i]); if (DeleteFileW(p)) done++; }
    if (removed) *removed += done; return n - done; }
// one start: the log about to be overwritten goes to the history, then the history is trimmed
inline Result start(const wchar_t *dir, const wchar_t *prevFile, const wchar_t *base, int keep) {
    Result r; if (keep <= 0) return r; r.moved = archive(dir, prevFile, base, r.name, 80) ? 1 : 0; r.kept = prune(dir, base, keep, &r.removed); return r; }
#endif
}
