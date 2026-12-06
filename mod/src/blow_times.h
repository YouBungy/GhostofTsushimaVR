// GoTVR 30 Nov 2026 (owner: "for enemies I have already accounted up to this point it should work fine right??"). How long each attack takes from the
// game's first ask about it to its blow reaching the blade - the clock the owner's wind-up rule runs on (the last quarter of that time and 0.2 s
// around the blow). It was learned at every defended blow but kept in memory only, 32 attack types: every start of the game began again at the
// 900 ms guess. This table is saved (one line per change, the last line of an attack wins) and loaded at start. Pure; the file is the caller's.
#pragma once
#include <cstdint>
#include <cstdio>
namespace blow_times {
struct Table {
    static const int N = 1024;   /* owner, 30 Nov 14:58: "INCREASE THE SIZE" (it was 32 in memory, then 128) */
    uint64_t atk[N] = {}; uint32_t ms[N] = {}; int n = 0, next = 0;
    int find(uint64_t a) const { for (int k = 0; k < n; k++) if (atk[k] == a) return k; return -1; }
    uint32_t get(uint64_t a, uint32_t fallback) const { const int k = a ? find(a) : -1; return k >= 0 && ms[k] ? ms[k] : fallback; }
    // a measured time: the first is taken as it is, later ones move the kept value a third of the way (as before). true = the kept value changed
    // by saveStepMs or more, or the attack is new - worth a line in the file
    bool learn(uint64_t a, uint64_t measured, uint32_t saveStepMs = 30) {
        if (!a || measured < 250 || measured > 4000) return false;
        int k = find(a);
        if (k < 0) { k = n < N ? n++ : (next++ % N); atk[k] = a; ms[k] = (uint32_t)measured; return true; }
        const uint32_t old = ms[k]; ms[k] = (uint32_t)((old * 2ull + measured) / 3);
        return (ms[k] > old ? ms[k] - old : old - ms[k]) >= saveStepMs; }
    void set(uint64_t a, uint32_t v) { if (!a || v < 250 || v > 4000) return; int k = find(a); if (k < 0) { if (n >= N) return; k = n++; atk[k] = a; } ms[k] = v; }
    int load(FILE *f) { int lines = 0; unsigned long long a = 0; unsigned v = 0; while (f && fscanf(f, "%llx %u", &a, &v) == 2) { set(a, v); lines++; } return lines; }
    static void line(FILE *f, uint64_t a, uint32_t v) { if (f) fprintf(f, "%016llx %u\n", (unsigned long long)a, (unsigned)v); }
};
}
