#pragma once
// 22 Nov (owner, fifth headset run: "LOOK AT THE LAG, IT HAPPENED AGAIN AT THE SAME EXACT TIME"). What five runs say: the
// stall is inside the VR runtime's xrEndFrame (VirtualDesktopXR), 20 - 100 ms at a time - once every 10.00 s all run, at a
// tick position that is the same in every run of the day (about 7.1 - 7.5 s into each 10 s of the PC's uptime clock: a
// timer that has been running since long before the game started), and many times a second in the last seconds of the
// prologue's fight. The fifth run's GPU readings rule out a full graphics card (65 - 71 %, 9 of 24 GB) and a program
// whose GPU use jumps. Nothing so far says what the PROCESSOR and the DISK are doing in those exact moments, and for whom.
// This keeps four snapshots a second of every program's processor time, disk / device traffic and hard page faults
// (one NtQuerySystemInformation call, on a below-normal thread). When the host sees an xrEndFrame of 45 ms or more it
// asks for a report, and one line says what was different in the quarter second around the stall from the ten seconds
// before it: the programs that used MORE processor time than usual, the ones that moved the most data, hard page faults,
// how full the processor was, and where the stall sits on the 10 s clock. These wide windows identify correlations,
// not the blocked thread or a cause; use runtime/CPU events to prove attribution. At most one line a second.
// stall_probe_log (gotvr.ini, read only): 1 on, 0 off; absent = on in the
// GoTVR-vr-test profile only. Nothing in the VR session is touched.
#include <windows.h>
#include <atomic>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

namespace stall_probe {
#pragma pack(push, 8)
struct ProcessInfo {   // SYSTEM_PROCESS_INFORMATION, x64 (the fields used; checked below)
    ULONG NextEntryOffset, NumberOfThreads; LARGE_INTEGER WorkingSetPrivateSize; ULONG HardFaultCount, ThreadsHigh; ULONGLONG CycleTime;
    LARGE_INTEGER CreateTime, UserTime, KernelTime; USHORT NameLength, NameMax; ULONG pad0; wchar_t *NameBuffer; LONG BasePriority; ULONG pad1;
    HANDLE UniqueProcessId, ParentId; ULONG HandleCount, SessionId; ULONG_PTR Key; SIZE_T PeakVirtualSize, VirtualSize; ULONG PageFaultCount, pad2;
    SIZE_T PeakWorkingSet, WorkingSet, q0, q1, q2, q3, Pagefile, PeakPagefile, PrivatePages;
    LARGE_INTEGER ReadOps, WriteOps, OtherOps, ReadBytes, WriteBytes, OtherBytes;
};
#pragma pack(pop)
static_assert(offsetof(ProcessInfo, UserTime) == 0x28 && offsetof(ProcessInfo, KernelTime) == 0x30 && offsetof(ProcessInfo, NameLength) == 0x38 && offsetof(ProcessInfo, NameBuffer) == 0x40, "process information layout");
static_assert(offsetof(ProcessInfo, UniqueProcessId) == 0x50 && offsetof(ProcessInfo, PageFaultCount) == 0x80 && offsetof(ProcessInfo, ReadBytes) == 0xE8 && offsetof(ProcessInfo, OtherBytes) == 0xF8 && offsetof(ProcessInfo, HardFaultCount) == 0x10, "process information layout");

struct Entry { unsigned pid = 0; unsigned hardFaults = 0; unsigned long long cpu = 0, io = 0; };   // cpu in 100 ns
struct Snapshot { unsigned long long at = 0; int n = 0; Entry e[640]; const Entry *find(unsigned pid) const { for (int i = 0; i < n; i++) if (e[i].pid == pid) return &e[i]; return nullptr; } };
struct Name { unsigned pid = 0; wchar_t exe[40] = L""; };
struct Rank { unsigned pid = 0; double v = 0; };
inline void rank(Rank *top, int k, unsigned pid, double v) { for (int i = 0; i < k; i++) if (v > top[i].v) { for (int j = k - 1; j > i; j--) top[j] = top[j - 1]; top[i].pid = pid; top[i].v = v; return; } }
// What was different between snapshots a and b from the stretch base..a. Pure: tested without Windows.
struct Finding { Rank excess[5], io[3], faults[2]; double busyPct = 0; unsigned long long windowMs = 0; };
inline Finding compare(const Snapshot &base, const Snapshot &a, const Snapshot &b, unsigned processors) {
    Finding f; f.windowMs = b.at > a.at ? b.at - a.at : 0; if (!f.windowMs) return f;
    const double baseMs = a.at > base.at ? (double)(a.at - base.at) : 0.0; double all = 0;
    for (int i = 0; i < b.n; i++) { const Entry &now = b.e[i]; if (!now.pid) continue;   // pid 0: the idle process
        const Entry *was = a.find(now.pid); if (!was || now.cpu < was->cpu) continue;
        const double usedMs = (double)(now.cpu - was->cpu) / 10000.0; all += usedMs;
        const Entry *old = baseMs > 0 ? base.find(now.pid) : nullptr;
        const double usualMs = old && was->cpu >= old->cpu ? (double)(was->cpu - old->cpu) / 10000.0 * (double)f.windowMs / baseMs : 0.0;
        rank(f.excess, 5, now.pid, usedMs - usualMs);
        if (now.io >= was->io) rank(f.io, 3, now.pid, (double)(now.io - was->io) / 1048576.0);
        if (now.hardFaults >= was->hardFaults) rank(f.faults, 2, now.pid, (double)(now.hardFaults - was->hardFaults)); }
    f.busyPct = processors ? all / ((double)f.windowMs * processors) * 100.0 : 0.0; return f;
}
struct Probe {
    static const int RING = 48;                 // 12 s at four a second
    Snapshot *ring = nullptr; int head = 0, count = 0; Name names[640]; int nNames = 0;
    SRWLOCK lock = SRWLOCK_INIT; char lines[4][760]; int nLines = 0;
    std::atomic<unsigned long long> wantStart{0}, wantMs{0}; std::atomic<int> state{0}; std::atomic<bool> stop{false};
    unsigned long long lastReportAt = 0; unsigned stalls = 0, processors = 1; HANDLE thread = nullptr; char why[120] = "";
    typedef LONG (WINAPI *Query)(ULONG, void *, ULONG, ULONG *);
    static DWORD WINAPI entry(void *self) { ((Probe *)self)->run(); return 0; }
    const wchar_t *nameOf(unsigned pid) const { for (int i = 0; i < nNames; i++) if (names[i].pid == pid) return names[i].exe; return L"?"; }
    void run() {
        const Query query = (Query)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
        ring = (Snapshot *)calloc(RING, sizeof(Snapshot)); ULONG cap = 2u << 20; unsigned char *buf = (unsigned char *)malloc(cap);
        if (!query || !ring || !buf) { snprintf(why, sizeof why, "no process list from Windows here"); state = -1; return; }
        SYSTEM_INFO si; GetSystemInfo(&si); processors = si.dwNumberOfProcessors ? si.dwNumberOfProcessors : 1;
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); state = 1;
        while (!stop.load()) {
            for (int i = 0; i < 5 && !stop.load(); i++) Sleep(50);
            ULONG got = 0; LONG st = query(5, buf, cap, &got);
            if (st == (LONG)0xC0000004 && got && got < (64u << 20)) { free(buf); cap = got + (256u << 10); buf = (unsigned char *)malloc(cap); if (!buf) { state = -1; return; } continue; }
            if (st < 0) continue;
            Snapshot &s = ring[head]; s.at = GetTickCount64(); s.n = 0; nNames = 0;
            for (const ProcessInfo *p = (const ProcessInfo *)buf;; p = (const ProcessInfo *)((const unsigned char *)p + p->NextEntryOffset)) {
                if (s.n < 640) { Entry &e = s.e[s.n++]; e.pid = (unsigned)(ULONG_PTR)p->UniqueProcessId; e.cpu = (unsigned long long)(p->UserTime.QuadPart + p->KernelTime.QuadPart);
                    e.io = (unsigned long long)(p->ReadBytes.QuadPart + p->WriteBytes.QuadPart + p->OtherBytes.QuadPart); e.hardFaults = p->HardFaultCount;
                    Name &nm = names[nNames++]; nm.pid = e.pid; size_t len = p->NameBuffer ? p->NameLength / sizeof(wchar_t) : 0; if (len > 39) len = 39;
                    if (len) memcpy(nm.exe, p->NameBuffer, len * sizeof(wchar_t)); nm.exe[len] = 0; if (!len) wcscpy(nm.exe, e.pid ? L"System" : L"Idle"); }
                if (!p->NextEntryOffset) break; }
            const int cur = head; head = (head + 1) % RING; if (count < RING) count++;
            const unsigned long long start = wantStart.load(), dur = wantMs.load();
            if (start && s.at >= start + dur) { wantStart = 0; report(cur, start, dur); }
        }
        free(buf);
    }
    void report(int cur, unsigned long long start, unsigned long long dur) {
        // a: the newest snapshot taken before the stall began; base: the oldest one kept (up to 12 s back)
        int a = -1, base = -1; for (int k = 1; k < count; k++) { const int i = (cur - k + RING) % RING; if (a < 0 && ring[i].at <= start) a = i; base = i; }
        if (a < 0 || base < 0 || a == cur) return;
        const Finding f = compare(ring[base], ring[a], ring[cur], processors); char line[760];
        int o = snprintf(line, sizeof line, "STALL %llu ms in xrEndFrame at tick %llu (%.2f s on the 10 s clock; stall %u) | in the %llu ms around it all programs used %.0f %% of %u processor threads | more processor time than in the %.0f s before:",
                         dur, start, (double)(start % 10000) / 1000.0, stalls, f.windowMs, f.busyPct, processors, (double)(ring[a].at - ring[base].at) / 1000.0);
        for (int i = 0; i < 5 && f.excess[i].pid && f.excess[i].v >= 3.0; i++) if (o > 0 && (size_t)o < sizeof line) o += snprintf(line + o, sizeof line - (size_t)o, " %ls +%.0f ms,", nameOf(f.excess[i].pid), f.excess[i].v);
        if (o > 0 && (size_t)o < sizeof line) o += snprintf(line + o, sizeof line - (size_t)o, " | data moved:");
        for (int i = 0; i < 3 && f.io[i].pid && f.io[i].v >= 0.05; i++) if (o > 0 && (size_t)o < sizeof line) o += snprintf(line + o, sizeof line - (size_t)o, " %ls %.1f MB,", nameOf(f.io[i].pid), f.io[i].v);
        if (o > 0 && (size_t)o < sizeof line) o += snprintf(line + o, sizeof line - (size_t)o, " | hard page faults:");
        for (int i = 0; i < 2 && f.faults[i].pid && f.faults[i].v >= 1.0; i++) if (o > 0 && (size_t)o < sizeof line) o += snprintf(line + o, sizeof line - (size_t)o, " %ls %.0f,", nameOf(f.faults[i].pid), f.faults[i].v);
        AcquireSRWLockExclusive(&lock); if (nLines < 4) { memcpy(lines[nLines], line, sizeof line); lines[nLines][sizeof line - 1] = 0; nLines++; } ReleaseSRWLockExclusive(&lock);
    }
    void start() { if (thread) return; thread = CreateThread(nullptr, 0, entry, this, 0, nullptr); if (!thread) { snprintf(why, sizeof why, "the sampling thread could not be started"); state = -1; } }
    void end() { stop = true; if (thread) { WaitForSingleObject(thread, 2000); CloseHandle(thread); thread = nullptr; } }
    // The host's frame loop: an xrEndFrame that took durMs, begun at tick startAt. At most one report a second.
    void stall(unsigned long long startAt, unsigned long long durMs) { stalls++; if (state.load() != 1 || wantStart.load() || startAt < lastReportAt + 1000) return; lastReportAt = startAt; wantMs = durMs; wantStart = startAt; }
    bool pop(char *out, size_t cap) { bool got = false; AcquireSRWLockExclusive(&lock); if (nLines > 0) { snprintf(out, cap, "%s", lines[0]); for (int i = 1; i < nLines; i++) memcpy(lines[i - 1], lines[i], sizeof lines[0]); nLines--; got = true; } ReleaseSRWLockExclusive(&lock); return got; }
};
// The comparison, checked at start-up: the program that did something only in the window must come first.
inline bool selfTest() {
    static Snapshot base, a, b; base = Snapshot(); a = Snapshot(); b = Snapshot(); base.at = 1000; a.at = 11000; b.at = 11250;
    const unsigned pids[4] = {0, 10, 20, 30}; base.n = a.n = b.n = 4; for (int i = 0; i < 4; i++) base.e[i].pid = a.e[i].pid = b.e[i].pid = pids[i];
    a.e[0].cpu = 900000000ull; b.e[0].cpu = 920000000ull;                         // idle: ignored
    a.e[1].cpu = 400000000ull; b.e[1].cpu = 410000000ull;                         // the game: 4 threads' worth all along (40 s in 10 s, 1 s in 250 ms)
    a.e[2].cpu = 100000ull; b.e[2].cpu = 900000ull; b.e[2].io = 30ull << 20;      // the burst: 0.01 s in 10 s, then 80 ms in the window, 30 MB
    a.e[3].cpu = 2000000ull; b.e[3].cpu = 2050000ull; b.e[3].hardFaults = 40;     // a steady small one, with page faults
    const Finding f = compare(base, a, b, 8);
    return f.windowMs == 250 && f.excess[0].pid == 20 && f.excess[0].v > 79.0 && f.excess[0].v < 80.1 && f.io[0].pid == 20 && f.io[0].v == 30.0 && f.faults[0].pid == 30 && f.faults[0].v == 40.0
        && f.busyPct > 54.0 && f.busyPct < 55.0 && (f.excess[1].pid != 10 || f.excess[1].v < 1.0);
}
}
