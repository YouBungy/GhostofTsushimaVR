// gpt.h - 0.22.83 P0 of docs/NATIVE_STEREO_REVIEW.md: GPU and CPU time per pass, per eye, per view - and the render items per pass (the particle
// census over passes 45 .. 56, PARTICLES_RIGHT_EYE_DIAGNOSIS.md 3.1).
//
// "Without this every 'share X' claim is a guess." What it measures:
//  - GPU: a timestamp after every RT_Bind of a pass (ui::hRT; the bind records into the pass's own command list and is the first thing a pass records),
//    resolved into a readback ring right there. Per render (one eye's half: frameCtr() differs per eye in same-frame) the marks are sorted by GPU
//    time and each interval goes to the pass / view of the mark that opens it: pass p's draws land in the list after its body (trans.h's finding), so
//    the interval [bind of p, the next bind] is p's GPU work. A render's last interval (to its Present / the next render) is not counted. Direct
//    command lists only (one queue clock); a compute pass without a bind is counted in the pass before it.
//  - CPU: the time inside each pass body (Pass_Body 0x9B55D0, every thread) - recording, not GPU work.
//  - items: the render items of the pass's range (view + 0x13C4 + pass * 8), once per render and pass (chunked bodies read the same range).
//  Views: the main view (both eyes) and every other view seen (the sun's cascades, spot shadows, reflections ...) by its pointer, V1 .. V31.
// GPUPASS/10s prints, per view and pass: GPU ms per render left / right, CPU ms per render left / right, items per render left / right.
// debug_pass_gpu_timing (gotvr.ini, 0) or near.txt "gputime 1|0". Off: nothing is recorded (one relaxed load per bind and body).
// Fail closed: no device / heap / readback -> off for the run, logged. A mark whose list is not a direct list is skipped (counted).
namespace gpt {
static std::atomic<int> on{0};
enum { CAP = 1 << 16, LAG = 1 << 14, NV = 32, NP = NPASS, GMAX = 8192 };
struct Meta { std::atomic<u32> seq; u32 render; uint16_t pass; u8 eye, view, list; };   // 0.22.158 A3 attempt 3: + the command list (its slot in lists[])
static Meta meta[CAP];
static std::atomic<u32> wr{0}, rd{0};
static ID3D12QueryHeap *heap = nullptr; static ID3D12Resource *rb = nullptr; static u64 *rbP = nullptr; static std::atomic<int> state{0};   // 0 not made, 1 ready, -1 failed
static std::atomic<int> lk{0};
static std::atomic<u8 *> views[NV];   // [0] = the main view
static std::atomic<u64> nMarks{0}, nNotDirect{0}, nNoList{0}, nLate{0}, nGroups{0}, nDropped{0}, nFull{0};
static std::atomic<u32> lastRender[2][NV][NP];
static std::atomic<u64> cpuUs[2][NV][NP], items[2][NV][NP];
static double gpuMs[2][NV][NP]; static u64 rendersGpu[2] = {0, 0}; static double spanMs[2] = {0, 0}, gapMs[2] = {0, 0}; static u64 gapN[2] = {0, 0}, prevLast = 0;   // gap: the GPU time from the previous render's last bind to this render's first (its post / present, this render's work before its first bind - compute, shadows - and any idle)
// 0.22.158 A3 attempt 3 (the cascades' cost per eye): the shadow views record on worker lists outside the main view's mark group, so their marks fell
// between groups (GPU L 0.00 / R 0.2, CPU 0). Now (1) GPU: each mark's interval runs to the NEXT mark on the SAME command list (a list's timestamps
// bracket exactly its own work), (2) the eye of a mark is the eye the main view had in the same render (renderEye; the bind's own eye otherwise),
// (3) CPU: a bind's recording time runs to the next bind on the same context (the pass bodies never see the shadow views)
enum { NL = 256 }; static std::atomic<ID3D12GraphicsCommandList *> lists[NL]; static std::atomic<u8> listMarked[NL]; static std::atomic<u32> listRender[NL]; static std::atomic<u64> nEndMarks{0}; static std::atomic<u32> renderEye[256];   // (render << 1 | eye) + 1 of the main view
static double gpuL[2][NV][NP]; static std::atomic<u64> recUs[2][NV][NP]; static std::atomic<u64> nListFull{0};
struct LPrev { u64 ts; u32 render; uint16_t pass; u8 view, eye; bool ok; }; static LPrev lprev[NL];
static int listFind(ID3D12GraphicsCommandList *gl) { for (int i = 0; i < NL - 1; i++) { ID3D12GraphicsCommandList *v = lists[i].load(std::memory_order_relaxed); if (v == gl) return i; if (!v) return -1; } return -1; }
static int listIdx(ID3D12GraphicsCommandList *gl) { for (int i = 0; i < NL - 1; i++) { ID3D12GraphicsCommandList *v = lists[i].load(std::memory_order_relaxed); if (v == gl) return i; if (!v) { ID3D12GraphicsCommandList *exp = nullptr; if (lists[i].compare_exchange_strong(exp, gl)) return i; if (exp == gl) return i; } } nListFull++; return NL - 1; }
static int eyeOf(u32 render, int fallback) { const u32 x = renderEye[render & 255].load(std::memory_order_relaxed); return x && ((x - 1) >> 1) == (render & 0x7FFFFFFFu) ? (int)((x - 1) & 1) : fallback; }
static std::atomic<u64> renders[2]; static std::atomic<u32> lastAny[2];   // renders per eye (a new render id in a main-view body)
static double tickHz = 0;
static int viewIdx(u8 *view, u8 *mainV) {
    if (!view) return -1; if (view == mainV) { views[0] = mainV; return 0; }
    if (!readable(view, 8)) return -1;   // 0.22.155 A3: a context whose +0x2A60 is no view (0x100000000 / 0x200000000 seen) took a slot for the run
    for (int i = 1; i < NV; i++) { u8 *v = views[i].load(std::memory_order_relaxed); if (v == view) return i; if (!v) { u8 *exp = nullptr; if (views[i].compare_exchange_strong(exp, view)) return i; if (exp == view) return i; } }
    return -1; }
static int eyeNow() { const int zp = g_zPhase.load(std::memory_order_relaxed); return zp >= 0 ? (zp == 1 ? 1 : 0) : (g_camEye.load(std::memory_order_relaxed) == 1 ? 1 : 0); }
// the per-render attribution (pure: tested): n marks (timestamp, key) of ONE render, in any order -> each interval to the key of the mark opening it;
// the last mark's interval is not counted. Returns the span (last - first) in ticks, or 0 if any interval exceeds maxTicks (a hitch: the render dropped)
struct Mk { u64 ts; u32 key; };
static void sortMk(Mk *m, int n) { for (int i = 1; i < n; i++) { const Mk x = m[i]; int j = i - 1; while (j >= 0 && m[j].ts > x.ts) { m[j + 1] = m[j]; j--; } m[j + 1] = x; } }
static u64 attribute(Mk *m, int n, u64 maxTicks, void (*add)(u32 key, u64 ticks, void *), void *ud) {
    if (n < 2) return 0; sortMk(m, n);
    for (int i = 0; i + 1 < n; i++) if (m[i + 1].ts - m[i].ts > maxTicks) return 0;
    for (int i = 0; i + 1 < n; i++) add(m[i].key, m[i + 1].ts - m[i].ts, ud);
    return m[n - 1].ts - m[0].ts; }
// 0.22.158 A3 attempt 3: the end of each marked list - ID3D12GraphicsCommandList::Close (vtable 9) - closes its last pass's interval (a shadow view is
// often ONE bind on its own list: without this its whole cost was the unmeasured tail)
typedef HRESULT (STDMETHODCALLTYPE *FnClose)(ID3D12GraphicsCommandList *); static FnClose oClose = nullptr;
static HRESULT STDMETHODCALLTYPE hClose(ID3D12GraphicsCommandList *gl) {
    if (on.load(std::memory_order_relaxed) && state.load(std::memory_order_relaxed) > 0 && gl) { const int lid = listFind(gl);
        if (lid >= 0 && listMarked[lid].exchange(0)) { const u32 n = wr.fetch_add(1); if (n - rd.load(std::memory_order_relaxed) < (u32)(CAP - LAG)) { const u32 s = n & (CAP - 1); Meta &m = meta[s];
                m.render = listRender[lid].load(std::memory_order_relaxed); m.pass = 0xFFFF; m.eye = 0; m.view = 0; m.list = (u8)lid; rbP[s] = 0;
                gl->EndQuery(heap, D3D12_QUERY_TYPE_TIMESTAMP, s); gl->ResolveQueryData(heap, D3D12_QUERY_TYPE_TIMESTAMP, s, 1, rb, (UINT64)s * 8); m.seq.store(n + 1, std::memory_order_release); nEndMarks++; } else nFull++; } }
    return oClose(gl); }
static bool make(ID3D12GraphicsCommandList *gl) {
    if (state.load() > 0) return true; if (state.load() < 0) return false;
    while (lk.exchange(1)) SwitchToThread();
    if (state.load()) { lk = 0; return state.load() > 0; }
    ID3D12Device *dv = nullptr; bool ok = SUCCEEDED(gl->GetDevice(IID_PPV_ARGS(&dv))) && dv;
    if (ok) { D3D12_QUERY_HEAP_DESC qd{}; qd.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP; qd.Count = CAP; ok = SUCCEEDED(dv->CreateQueryHeap(&qd, IID_PPV_ARGS(&heap))); }
    if (ok) { D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_READBACK; D3D12_RESOURCE_DESC d{}; d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; d.Width = (UINT64)CAP * 8; d.Height = 1; d.DepthOrArraySize = 1; d.MipLevels = 1; d.SampleDesc.Count = 1; d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ok = SUCCEEDED(dv->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&rb))); }
    if (ok) ok = SUCCEEDED(rb->Map(0, nullptr, (void **)&rbP)) && rbP;
    if (dv) dv->Release();
    if (ok) memset(rbP, 0, (size_t)CAP * 8);
    if (ok && !oClose) { void *fc = (*(void ***)gl)[9]; const MH_STATUS st = MH_CreateHook(fc, (void *)hClose, (void **)&oClose); const MH_STATUS en = st == MH_OK ? MH_EnableHook(fc) : st; logf("GPUPASS: command-list Close hook %s (each list's last pass timed)", MH_StatusToString(en)); }
    state = ok ? 1 : -1; lk = 0;
    logf(ok ? "GPUPASS: timestamps ready (%d marks in the ring)" : "GPUPASS: the query heap / readback could not be made - pass timing OFF for this run", (int)CAP);
    return ok; }
// what each main-view pass binds (once per 10 s window: its first bind) - which pass is the sun's cascades / the fog / the UI / HiZ
// 0.22.155 A3 (docs/STEREO_MASTER_PLAN.md): every view, not only the main one, and the DEPTH attachment's size / format too (ctx + 0x308 -> + 0x18
// record, as the colour one at + 0x2C8): the sun's cascades are depth-only targets of the atlas size in their own views
struct Tgt { u8 *t; int w, h, fmt, dw, dh, dfmt, depth; u32 binds; }; static Tgt tgt[NV][NP]; static std::atomic<int> tgtLk{0};
static void natSize(u8 *att, int &w, int &h, int &f) { u8 *rr = (att && readable(att + 0x18, 8)) ? *(u8 **)(att + 0x18) : nullptr; ID3D12Resource *nat = rr ? taa::nativeRec(rr) : nullptr;
    if (nat) { const D3D12_RESOURCE_DESC d = nat->GetDesc(); w = (int)d.Width; h = (int)d.Height; f = (int)d.Format; } else { w = h = 0; f = -1; } }
static void noteTarget(u8 *ctx, int vi, int pass, const u8 *target) {
    if (pass < 0 || pass >= NP || vi < 0 || vi >= NV) return; while (tgtLk.exchange(1)) SwitchToThread(); Tgt &T = tgt[vi][pass]; T.binds++;
    if (!T.t) { T.t = (u8 *)target; T.depth = target && readable(target + 0x620, 4) ? *(const int *)(target + 0x620) : -9;
        natSize(readable(ctx + 0x2C8, 8) ? *(u8 **)(ctx + 0x2C8) : nullptr, T.w, T.h, T.fmt); natSize(readable(ctx + 0x308, 8) ? *(u8 **)(ctx + 0x308) : nullptr, T.dw, T.dh, T.dfmt); }
    tgtLk = 0; }
// ui::hRT, after the bind
// 0.22.277d: also a mark at the start of every pass BODY (compute passes bind no target: their GPU time used to land in the pass before them,
// or in the unmeasured gap before a render's first bind)
static void onBind(u8 *ctx, u8 *mainV, const u8 *target, bool body = false) {
    if (!on.load(std::memory_order_relaxed) || g_cfg.xr != 4 || !ctx) return;
    u8 *view = *(u8 **)(ctx + 0x2A60); const int pass = *(int *)(ctx + 0x2A50); if (pass < 0 || pass >= NP) return;
    const int vi = viewIdx(view, mainV); if (vi < 0) return;
    if (!body) noteTarget(ctx, vi, pass, target);
    ID3D12GraphicsCommandList *gl = taa::listOf(ctx); if (!gl) { nNoList++; return; }
    if (gl->GetType() != D3D12_COMMAND_LIST_TYPE_DIRECT) { nNotDirect++; return; }
    if (!make(gl)) return;
    const u32 n = wr.fetch_add(1); if (n - rd.load(std::memory_order_relaxed) >= (u32)(CAP - LAG)) { nFull++; return; }   // the reader is behind: no mark (the ring is never overrun)
    const u32 s = n & (CAP - 1); Meta &m = meta[s]; m.render = frameCtr(); m.pass = (uint16_t)pass; m.eye = (u8)eyeNow(); m.view = (u8)vi; m.list = (u8)listIdx(gl); rbP[s] = 0;
    listMarked[m.list] = 1; listRender[m.list] = m.render;
    if (vi == 0) renderEye[m.render & 255].store((((m.render & 0x7FFFFFFFu) << 1) | m.eye) + 1u, std::memory_order_relaxed);
    {   // the recording time of the previous bind on this context (this thread records it alone)
        static thread_local u8 *pc = nullptr; static thread_local LARGE_INTEGER pt; static thread_local u32 pr = 0; static thread_local uint16_t pp = 0; static thread_local u8 pv = 0;
        static LONGLONG qf = 0; if (!qf) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); qf = f.QuadPart ? f.QuadPart : 1; }
        LARGE_INTEGER now; QueryPerformanceCounter(&now);
        if (pc == ctx && pr == m.render) { const u64 us = (u64)((now.QuadPart - pt.QuadPart) * 1000000 / qf); if (us < 20000) recUs[eyeOf(pr, m.eye)][pv][pp].fetch_add(us, std::memory_order_relaxed); }
        pc = ctx; pt = now; pr = m.render; pp = (uint16_t)pass; pv = (u8)vi; }
    gl->EndQuery(heap, D3D12_QUERY_TYPE_TIMESTAMP, s); gl->ResolveQueryData(heap, D3D12_QUERY_TYPE_TIMESTAMP, s, 1, rb, (UINT64)s * 8);
    m.seq.store(n + 1, std::memory_order_release); nMarks++; }
// r1::hPassBody, around the body: items once per render and pass, CPU time
static void onBody(u8 *ctx, u8 *mainV, int pass, u64 us) {
    if (pass < 0 || pass >= NP) return; u8 *view = *(u8 **)(ctx + 0x2A60); const int vi = viewIdx(view, mainV); if (vi < 0) return;
    const int e = eyeNow(); const u32 r = frameCtr() + 1u;
    cpuUs[e][vi][pass].fetch_add(us, std::memory_order_relaxed);
    if (lastRender[e][vi][pass].exchange(r, std::memory_order_relaxed) != r) { const int b = *(int *)(view + 0x13C4 + pass * 8), en = *(int *)(view + 0x13C8 + pass * 8); items[e][vi][pass].fetch_add((u64)(en > b ? en - b : 0), std::memory_order_relaxed);
    }
    if (vi == 0 && lastAny[e].exchange(r, std::memory_order_relaxed) != r) renders[e]++; }
static Mk grp[GMAX]; static int gn = 0; static u32 gRender = 0; static int gEye = 0; static bool gOpen = false;
static void addG(u32 key, u64 t, void *) { const int v = (int)(key >> 8), p = (int)(key & 0xFF); if (v < NV && p < NP) gpuMs[gEye][v][p] += (double)t * 1000.0 / tickHz; }
static void closeGroup() {
    if (gOpen && gn >= 2 && tickHz > 0) { const u64 sp = attribute(grp, gn, (u64)(tickHz * 0.05), addG, nullptr);   // grp is sorted now
        if (sp) { rendersGpu[gEye]++; spanMs[gEye] += (double)sp * 1000.0 / tickHz; nGroups++; const u64 first = grp[0].ts, last = grp[gn - 1].ts;
            if (prevLast && first > prevLast && first - prevLast < (u64)(tickHz * 0.05)) { gapMs[gEye] += (double)(first - prevLast) * 1000.0 / tickHz; gapN[gEye]++; } prevLast = last; } else { nDropped++; prevLast = 0; } }
    gn = 0; gOpen = false; }
// every game tick: the marks at least LAG behind the writer (their lists ran long ago)
static void tick() {
    { static bool init = false; if (!init) { init = true; if (g_gptIni) { on = 1; logf("GPUPASS: debug_pass_gpu_timing 1 - pass timing on"); } } }
    if (state.load() <= 0) return;
    if (tickHz <= 0) { ID3D12CommandQueue *q = pub::queue(); UINT64 f = 0; if (q && SUCCEEDED(q->GetTimestampFrequency(&f)) && f) tickHz = (double)f; else return; }
    const u32 w = wr.load(); u32 r = rd.load();
    for (; w - r > (u32)LAG; r++) {
        const u32 s = r & (CAP - 1); Meta &m = meta[s];
        if (m.seq.load(std::memory_order_acquire) == r + 1) {
            const u64 ts = rbP[s];
            if (!ts) nLate++;
            else if (m.pass == 0xFFFF) { LPrev &L = lprev[m.list < NL ? m.list : NL - 1]; if (L.ok && L.render == m.render && ts > L.ts && ts - L.ts < (u64)(tickHz * 0.02)) gpuL[eyeOf(L.render, L.eye)][L.view][L.pass] += (double)(ts - L.ts) * 1000.0 / tickHz; L.ok = false; }   // 0.22.158 a list's end: its last pass's interval
            else { if (!gOpen || m.render != gRender || m.eye != gEye) { closeGroup(); gOpen = true; gRender = m.render; gEye = m.eye; }
                if (gn < GMAX) grp[gn++] = Mk{ts, ((u32)m.view << 8) | m.pass};
                LPrev &L = lprev[m.list < NL ? m.list : NL - 1];   // 0.22.158 the interval on its own list
                if (L.ok && L.render == m.render && ts > L.ts && ts - L.ts < (u64)(tickHz * 0.02)) gpuL[eyeOf(L.render, L.eye)][L.view][L.pass] += (double)(ts - L.ts) * 1000.0 / tickHz;
                L.ok = true; L.ts = ts; L.render = m.render; L.pass = m.pass; L.view = m.view; L.eye = m.eye; } } }
    rd.store(r); }
static void reset() { for (int i = 1; i < NV; i++) views[i] = nullptr;   /* 0.22.155 A3: the secondary views (the sun's cascades are views 1..N, dlss3/CASCADE.md) learned afresh each window - 32 slots were full after the load and every later cascade view was dropped */
    for (int e = 0; e < 2; e++) { for (int v = 0; v < NV; v++) for (int p = 0; p < NP; p++) { gpuMs[e][v][p] = 0; cpuUs[e][v][p] = 0; items[e][v][p] = 0; gpuL[e][v][p] = 0; recUs[e][v][p] = 0; } rendersGpu[e] = 0; spanMs[e] = 0; gapMs[e] = 0; gapN[e] = 0; renders[e] = 0; } }
// every 10 s (the 1 s logger): the table, then reset
static void log10s() {
    static u64 last = 0; const u64 now = GetTickCount64(); if (now - last < 10000) return; last = now;
    if (!on.load() && !g_peCensus) return;
    const double rL = (double)renders[0].load(), rR = (double)renders[1].load(); const double gL = (double)rendersGpu[0], gR = (double)rendersGpu[1];
    if (on.load()) logf("GPUPASS/10s: renders left %.0f right %.0f (GPU-timed %.0f / %.0f) | GPU per render, first bind to last bind: left %.2f ms right %.2f ms | before its first bind (since the previous render's last: that one's post / present + this one's compute / shadows + idle): left %.2f ms right %.2f ms | marks %llu, not a direct list %llu, no list %llu, not resolved in time %llu, ring full %llu, dropped renders (an interval > 50 ms) %llu",
        rL, rR, gL, gR, gL ? spanMs[0] / gL : 0.0, gR ? spanMs[1] / gR : 0.0, gapN[0] ? gapMs[0] / gapN[0] : 0.0, gapN[1] ? gapMs[1] / gapN[1] : 0.0, (unsigned long long)nMarks.exchange(0), (unsigned long long)nNotDirect.exchange(0), (unsigned long long)nNoList.exchange(0), (unsigned long long)nLate.exchange(0), (unsigned long long)nFull.exchange(0), (unsigned long long)nDropped.exchange(0));
    double tG[2] = {0, 0}, tC[2] = {0, 0};
    for (int v = 0; v < NV; v++) { u8 *vp = views[v].load(); if (!vp) continue; char b[1400]; int n = 0; int k = 0;
        for (int p = 0; p < NP; p++) { const double g0 = gL ? gpuMs[0][v][p] / gL : 0, g1 = gR ? gpuMs[1][v][p] / gR : 0, c0 = rL ? cpuUs[0][v][p].load() / 1000.0 / rL : 0, c1 = rR ? cpuUs[1][v][p].load() / 1000.0 / rR : 0;
            const double i0 = rL ? items[0][v][p].load() / rL : 0, i1 = rR ? items[1][v][p].load() / rR : 0;
            if (g0 < 0.005 && g1 < 0.005 && c0 < 0.005 && c1 < 0.005 && i0 < 0.5 && i1 < 0.5) continue;
            tG[0] += g0; tG[1] += g1; tC[0] += c0; tC[1] += c1;
            n += snprintf(b + n, sizeof b - n, " %d:%.2f/%.2f|%.2f/%.2f|%.0f/%.0f", p, g0, g1, c0, c1, i0, i1); k++;
            if (n > 1200) { logf("   GPUPASS %s%d: %s", v ? "V" : "main", v, b); n = 0; } }
        if (n) logf("   GPUPASS %s%d (%p): %s", v ? "V" : "main", v, (void *)vp, b); }
    if (on.load()) logf("   GPUPASS totals per render (pass: GPU ms L/R | CPU ms L/R | items L/R above): GPU left %.2f right %.2f ms, CPU in pass bodies left %.2f right %.2f ms", tG[0], tG[1], tC[0], tC[1]);
    if (on.load()) {   // 0.22.158 A3 attempt 3: per view - GPU by its own command lists, CPU recording between binds - per render of each eye (renders counted by the main view's bodies)
        double aG[2] = {0, 0}, aR[2] = {0, 0}; for (int v = 0; v < NV; v++) { if (!views[v].load()) continue; double g[2] = {0, 0}, rc[2] = {0, 0}; char b[1400]; int n = 0;
            for (int p = 0; p < NP; p++) { const double g0 = rL ? gpuL[0][v][p] / rL : 0, g1 = rR ? gpuL[1][v][p] / rR : 0, c0 = rL ? recUs[0][v][p].load() / 1000.0 / rL : 0, c1 = rR ? recUs[1][v][p].load() / 1000.0 / rR : 0;
                g[0] += g0; g[1] += g1; rc[0] += c0; rc[1] += c1; if (g0 >= 0.005 || g1 >= 0.005 || c0 >= 0.005 || c1 >= 0.005) n += snprintf(b + n, sizeof b - (size_t)n, " %d:%.3f/%.3f|%.3f/%.3f", p, g0, g1, c0, c1);
                if (n > 1250) { logf("   GPUPASS bylist %s%d (pass: GPU ms L/R by its own list | CPU recording ms L/R):%s", v ? "V" : "main", v, b); n = 0; } }
            aG[0] += g[0]; aG[1] += g[1]; aR[0] += rc[0]; aR[1] += rc[1];
            if (g[0] + g[1] + rc[0] + rc[1] >= 0.005) logf("   GPUPASS bylist %s%d: GPU left %.3f right %.3f ms, CPU recording left %.3f right %.3f ms per render%s%s", v ? "V" : "main", v, g[0], g[1], rc[0], rc[1], n ? " |" : "", n ? b : ""); }
        logf("   GPUPASS bylist totals per render: GPU left %.2f right %.2f ms, CPU recording left %.2f right %.2f ms (lists seen %d%s)", aG[0], aG[1], aR[0], aR[1], [] { int k = 0; for (auto &l : lists) if (l.load()) k++; return k; }(), nListFull.exchange(0) ? ", the list table was full" : ""); }
    if (on.load()) { while (tgtLk.exchange(1)) SwitchToThread();
        for (int v = 0; v < NV; v++) { char b[1400]; int n = 0;
            for (int p = 0; p < NP; p++) { Tgt &T = tgt[v][p]; if (!T.binds) continue; n += snprintf(b + n, sizeof b - (size_t)n, " %d:%ux c%dx%d f%d z%dx%d f%d d%d;", p, T.binds, T.w, T.h, T.fmt, T.dw, T.dh, T.dfmt, T.depth); T = Tgt{};
                if (n > 1250) { logf("   GPUPASS binds %s%d (pass: binds in 10 s, its first colour target WxH / DXGI format, depth target WxH / format, depth index):%s", v ? "V" : "main", v, b); n = 0; } }
            if (n) logf("   GPUPASS binds %s%d (pass: binds in 10 s, its first colour target WxH / DXGI format, depth target WxH / format, depth index):%s", v ? "V" : "main", v, b); }
        tgtLk = 0; }
    if (g_peCensus) { char b[700]; int n = 0; for (int p = 45; p <= 56; p++) n += snprintf(b + n, sizeof b - n, " %d:%.0f/%.0f", p, rL ? items[0][0][p].load() / rL : 0.0, rR ? items[1][0][p].load() / rR : 0.0);
        logf("   PARTICLES45/10s: main view render items per render, pass: left/right -%s (renders %.0f / %.0f)", b, rL, rR); }
    if (on.load()) tsp::log10s();   // 0.22.158 S1
    reset(); }
// the self-test of the attribution
static bool selfTest() {
    bool ok = true; auto c = [&](bool v, const char *w) { if (!v) logf("SELFTEST gpupass FAIL: %s", w); ok &= v; };
    static double acc[4]; auto add = [](u32 k, u64 t, void *) { if (k < 4) acc[k] += (double)t; };
    memset(acc, 0, sizeof acc); Mk m[5] = {{300, 2}, {100, 0}, {200, 1}, {450, 3}, {400, 2}};   // out of order: 100 p0, 200 p1, 300 p2, 400 p2, 450 p3 (last)
    const u64 sp = attribute(m, 5, 1000, add, nullptr);
    c(sp == 350, "the span is last - first"); c(acc[0] == 100 && acc[1] == 100 && acc[2] == 150, "each interval goes to the mark that opens it (sorted by GPU time)"); c(acc[3] == 0, "the last mark's interval is not counted");
    memset(acc, 0, sizeof acc); Mk h[3] = {{0, 0}, {10, 1}, {5000, 2}}; c(attribute(h, 3, 1000, add, nullptr) == 0 && acc[0] == 0 && acc[1] == 0, "an interval over the limit drops the whole render");
    memset(acc, 0, sizeof acc); Mk one[1] = {{7, 0}}; c(attribute(one, 1, 1000, add, nullptr) == 0, "one mark: nothing");
    u8 mv[16], v2[16], v3[16]; for (int i = 0; i < NV; i++) views[i] = nullptr; c(viewIdx(mv, mv) == 0 && viewIdx(v2, mv) == 1 && viewIdx(v3, mv) == 2 && viewIdx(v2, mv) == 1 && viewIdx(nullptr, mv) == -1, "views: main 0, the others by first sight");
    for (int i = 0; i < NV; i++) views[i] = nullptr;
    logf("SELFTEST gpupass (per-pass GPU attribution): %s", ok ? "PASS" : "FAIL"); return ok; }
} // namespace gpt
