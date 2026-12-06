#pragma once
#include "game_layout.h"
#include "activity_diagnostics.h"

// Included only in the isolated flat diagnostic build, after the game helpers.
namespace scripted_observer {
enum Kind { Pose, Launch, Stop, Mode, Plan, Outcome, Mark, Hit, Health, TargetToken, Target, Camera, OutcomeWrite, SceneCandidate, PairSnapshot, PairMember, ContactResult, CameraWriter, ActivityGate };
struct ContactScope {
    u8 *component = nullptr, *result = nullptr;
    u64 attack = 0;
    u8 *attacker = nullptr, *victim = nullptr;
    int before = -99, candidates = -1;
    bool ambiguous = false;
};
static thread_local ContactScope contact;
struct Record {
    Kind kind;
    u64 subject = 0, object = 0, id = 0;
    int value = -1;
    float data[6]{};
    u64 ms = 0, seq = 0;
    u32 frame = 0, thread = 0;
};
// Preserve bursty two-sided combat plus camera writers for the full eight
// second window. Overflow remains explicit; capacity is not proof of coverage.
static constexpr size_t capacity = 32768;
static SRWLOCK lock = SRWLOCK_INIT;
static Record ring[capacity], snapshot[capacity];
static u64 count = 0;
static std::atomic<u64> dropped{0};
static std::atomic<bool> enabled{false};
static u64 markerAt = 0, markerNumber = 0;
static std::atomic<u64> planNumber{0};
static const volatile u64 *sceneCandidateSlot = nullptr;
static bool pairProbeVerified = false;

static void initPairProbe() {
    // The key lookup starts at hero +0x3920. A separate membership query
    // starts at hero +0x3928. Both use the count at +0x39A0 and stride 16.
    constexpr u8 keyLookup[] = {0x48, 0x81, 0xC1, 0x20, 0x39, 0, 0, 0x44, 0x8B, 0xCA,
                                0x48, 0x63, 0x85, 0xA0, 0x39, 0, 0};
    constexpr u8 memberLookup[] = {0x49, 0x8D, 0x86, 0x28, 0x39, 0, 0, 0x66, 0x90, 0x48, 0x39, 0x38};
    pairProbeVerified = !memcmp(g_base + GV_RVA(0xB18E74), keyLookup, sizeof keyLookup)
        && !memcmp(g_base + GV_RVA(0x691CB7), memberLookup, sizeof memberLookup);
    logf("SCRIPT pair membership probe: %s", pairProbeVerified ? "verified" : "unavailable");
}

static void initSceneCandidate() {
    // Register and unregister store and clear the same module global before
    // dispatching EVID 186 and 187. This is only a skippable-scene candidate.
    const u32 slotRva = GV_RVA(0x34D9AD0);
    const u8 set[] = {0x48, 0x89, 0x0D, game_layout::guardByte(0x45, 0x65), game_layout::guardByte(0x6b, 0xb3), game_layout::guardByte(0xb0, 0xb1), 0x02};
    const u8 clear[] = {0x48, 0x89, 0x05, game_layout::guardByte(0xfc, 0x1c), game_layout::guardByte(0x6a, 0xb3), game_layout::guardByte(0xb0, 0xb1), 0x02};
    if (inExe(g_base + slotRva, sizeof(u64)) && readable(g_base + slotRva, sizeof(u64))
        && !memcmp(g_base + GV_RVA(0x9D2F84), set, sizeof set)
        && !memcmp(g_base + GV_RVA(0x9D2FCD), clear, sizeof clear)) {
        sceneCandidateSlot = reinterpret_cast<const volatile u64 *>(g_base + slotRva);
    }
    logf("SCRIPT scene candidate slot: %s", sceneCandidateSlot ? "verified" : "unavailable");
}

static void push(Record event) {
    if (!enabled.load(std::memory_order_relaxed)) return;
    if (!TryAcquireSRWLockExclusive(&lock)) { dropped++; return; }
    event.ms = GetTickCount64();
    event.frame = frameCtr();
    event.thread = GetCurrentThreadId();
    event.seq = ++count;
    ring[(count - 1) % capacity] = event;
    ReleaseSRWLockExclusive(&lock);
}

static void cameraWriter(u64 camera, u64 caller) {
    if (!enabled.load(std::memory_order_relaxed) || camera != camA() || !isCam(camera)
        || !inExe((const u8 *)caller, 1)) return;
    const auto *p = (const u8 *)camera;
    // The reset field invalidates temporal history. It is not scene ownership.
    push({CameraWriter, *(const u64 *)(p + 0x730), camera, caller - (u64)g_base,
          *(const int *)(p + 0x7D8)});
}

static void sampleSceneCandidate(u8 *hero, u64 camera) {
    if (!sceneCandidateSlot) return;
    static u64 last = 0, lastAt = 0;
    const u64 candidate = *sceneCandidateSlot;
    const u64 now = GetTickCount64();
    const bool changed = lastAt && candidate != last;
    if (lastAt && !changed && now - lastAt < 250) return;
    push({SceneCandidate, (u64)hero, camera, candidate, candidate ? 1 : 0,
          {changed ? 1.0f : 0.0f}});
    last = candidate;
    lastAt = now;
}

static void samplePairMembership(u8 *hero) {
    if (!pairProbeVerified) return;
    struct Entry { int key; u32 reserved; u64 member; };
    static_assert(sizeof(Entry) == 16);
    constexpr int capacity = (0x39A0 - 0x3920) / sizeof(Entry);
    static u64 lastAt = 0, number = 0;
    static u8 *lastHero = nullptr;
    static int lastCount = -1;
    static Entry last[capacity]{};
    if (!hero || !readable(hero + 0x3920, 0x84)) { lastAt = 0; return; }
    const auto *countAddress = reinterpret_cast<const volatile int *>(hero + 0x39A0);
    const int count = *countAddress;
    if (count < 0 || count > capacity) { lastAt = 0; return; }
    Entry entries[capacity]{}, check[capacity]{};
    memcpy(entries, hero + 0x3920, count * sizeof(Entry));
    MemoryBarrier();
    memcpy(check, hero + 0x3920, count * sizeof(Entry));
    if (*countAddress != count) return;
    bool changed = hero != lastHero || count != lastCount;
    for (int i = 0; i < count; i++) {
        if (entries[i].key != check[i].key || entries[i].member != check[i].member) return;
        changed |= entries[i].key != last[i].key || entries[i].member != last[i].member;
    }
    const u64 now = GetTickCount64();
    if (lastAt && !changed && now - lastAt < 250) return;
    const u64 snapshot = ++number;
    push({PairSnapshot, (u64)hero, 0, snapshot, count});
    for (int i = 0; i < count; i++) {
        push({PairMember, (u64)hero, entries[i].member, snapshot, entries[i].key, {(float)i}});
    }
    lastHero = hero;
    lastCount = count;
    lastAt = now;
    memcpy(last, entries, count * sizeof(Entry));
}

static void pose() {
    if (!enabled.load(std::memory_order_relaxed)) return;
    auto *hero = fp::heroPtr();
    Record event{Pose, (u64)hero, 0, g_jinActId.load(), g_jinMode.load()};
    if (hero && readable(hero + 0x150, 64)) {
        const auto *m = (const float *)(hero + 0x150);
        for (int i = 0; i < 3; i++) event.data[i] = m[12 + i];
        event.data[3] = atan2f(m[1], m[0]) * 57.2957795f; // Native root +X heading candidate.
        event.object = std::isfinite(event.data[0]) && std::isfinite(event.data[1])
            && std::isfinite(event.data[2]) && std::isfinite(event.data[3]);
    }
    event.data[4] = hero && readable(hero + 0x39A0, 4) ? *(const int *)(hero + 0x39A0) : -1;
    event.data[5] = hero && readable(hero + 0x1974, 4) ? *(const float *)(hero + 0x1974) : -1;
    push(event);
    samplePairMembership(hero);

    const u64 camera = camA();
    sampleSceneCandidate(hero, camera);
    if (!isCam(camera)) return;
    Record view{Camera, (u64)hero, camera};
    // Existing CAM-A position and world-basis fields. The basis is a direction,
    // so compare it with root heading only after verifying their conventions.
    memcpy(view.data, (const void *)(camera + 0x550), 3 * sizeof(float));
    memcpy(view.data + 3, (const void *)(camera + 0x140), 3 * sizeof(float));
    for (float value : view.data) if (!std::isfinite(value)) return;
    push(view);
}

static void mark(const char *label) {
    if (!enabled.load(std::memory_order_relaxed)) return;
    if (!label || !*label) { logf("SCRIPT_MARK_REJECTED,missing label"); return; }
    if (markerAt) { logf("SCRIPT_MARK_REJECTED,window still recording"); return; }
    if (!markerAt) markerAt = GetTickCount64();
    push({Mark, 0, 0, ++markerNumber});
    logf("SCRIPT_LABEL,%llu,%s", markerNumber, label);
}

static void markFromFile() {
    // A prepared label works for F6; rewriting the file also marks directly.
    // Sanitize CSV delimiters and newlines so a label cannot forge log rows.
    wchar_t file[MAX_PATH];
    swprintf(file, MAX_PATH, L"%ls\\scripted-mark.txt", g_dir);
    char label[160]{};
    if (FILE *f = _wfopen(file, L"rb")) {
        const size_t n = fread(label, 1, sizeof(label) - 1, f);
        fclose(f);
        for (size_t i = 0; i < n; ++i)
            if ((unsigned char)label[i] < 32 || label[i] == ',' || label[i] == '"') label[i] = ' ';
        size_t end = n;
        while (end && label[end - 1] == ' ') label[--end] = 0;
        size_t start = 0;
        while (label[start] == ' ') ++start;
        if (start) memmove(label, label + start, strlen(label + start) + 1);
    }
    mark(label);
}

static void pollMarker() {
    if(g_diagnosticTest) {
        static activity_diagnostics::Keys keys;
        unsigned down=0;for(unsigned i=0;i<7;i++)if(GetAsyncKeyState(VK_NUMPAD1+i)&0x8000)down|=1u<<i;
        DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        const bool ctrl=(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0;
        const bool alt=(GetAsyncKeyState(VK_MENU)&0x8000)!=0;
        const bool shift=(GetAsyncKeyState(VK_SHIFT)&0x8000)!=0;
        const unsigned key=keys.poll(down,pid==GetCurrentProcessId(),ctrl||alt||shift,ctrl&&!alt&&!shift);
        if(key==7||key==8)g_assnMark.store((int)key);   // 0.22.235 the assassination marks also log what the game's prompts show right then (ASSN MARK)
        if(const char* label=activity_diagnostics::label(key))mark(label);
        return; // No F6 or old marker-file hotkeys in the new mode.
    }
    static bool keyWasDown = false;
    const SHORT state = GetAsyncKeyState(VK_F6);
    const bool down = (state & 0x8000) != 0;
    DWORD foregroundPid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &foregroundPid);
    if (((state & 1) || (down && !keyWasDown)) && foregroundPid == GetCurrentProcessId())
        markFromFile();
    keyWasDown = down;

    wchar_t file[MAX_PATH];
    swprintf(file, MAX_PATH, L"%ls\\scripted-mark.txt", g_dir);
    WIN32_FILE_ATTRIBUTE_DATA data{};
    static bool initialized = false;
    static FILETIME last{};
    if (GetFileAttributesExW(file, GetFileExInfoStandard, &data)
        && CompareFileTime(&last, &data.ftLastWriteTime) != 0) {
        if (initialized) markFromFile();
        last = data.ftLastWriteTime;
    }
    initialized = true;
}

static void drain() {
    if (!markerAt || GetTickCount64() < markerAt + 4000) return;
    const u64 from = markerAt > 4000 ? markerAt - 4000 : 0;
    const u64 until = markerAt + 4000;
    size_t size = 0;
    AcquireSRWLockExclusive(&lock);
    const u64 oldest = count > capacity ? count - capacity : 0;
    const bool clipped = !count || ring[oldest % capacity].ms > from;
    for (u64 i = oldest; i < count; i++) {
        const auto &e = ring[i % capacity];
        if (e.ms >= from && e.ms <= until) snapshot[size++] = e;
    }
    const u64 lost = dropped.exchange(0);
    ReleaseSRWLockExclusive(&lock);
    logf("SCRIPT_WINDOW,%llu,%llu,%u,%llu,%d", from, until, (unsigned)size, lost, clipped);
    logf("SCRIPT_BUFFER,%zu,%zu", capacity, size);
    for (size_t i = 0; i < size; i++) {
        const auto &e = snapshot[i];
        logf("SCRIPT_EVENT,%llu,%llu,%u,%u,%d,%llx,%llx,%llx,%d,%.6g,%.6g,%.6g,%.6g,%.6g,%.6g",
             e.seq, e.ms, e.frame, e.thread, (int)e.kind, e.subject, e.object, e.id, e.value,
             e.data[0], e.data[1], e.data[2], e.data[3], e.data[4], e.data[5]);
    }
    logf("SCRIPT_END,%llu,%u", until, (unsigned)size);
    markerAt = 0;
}
}
