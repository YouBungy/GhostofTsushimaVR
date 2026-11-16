// xrafwcap.h - GoTVR host 0.18.28 (docs/AFW_TEMPORAL.md, Phase 0: the ghost metric): one AFW capture to GoTVR\afwcap_<n>.bin (afwcapfmt.h).
// Trigger: Ctrl+Alt+F9 (anywhere), or a file GoTVR\afwcap.go (deleted when taken; checked every 45 headset frames). No INI key.
// What it saves: every completed eye image of the current generation still in the history (3 per eye: colour, depth, pose, fov, its motion vectors
// once the game publishes them) and - for each eye that has a native image of the SAME frame as the other eye's plus an older one of its own
// (same-frame pairs: xr=4 / AFW off) - a REFERENCE: today's GPU warp of that eye built from the other eye's image (A) and its own older one (B),
// to the native image's own pose and frustum. tools/afwscore.cpp warps the same inputs on the CPU (afwref.h), checks it agrees with the GPU's, and
// scores the warp against the native image (the ghost score: depth < 1 m, a 10 px band round depth edges).
// Costs one stall of the headset frame it runs in (~0.1-0.3 s; the file is written on its own thread).
#pragma once
#include "afwcapfmt.h"
#include <array>
#ifndef AFWCAP_PART
#define AFWCAP_PART (64u << 20)   // bytes per file part (the self-test makes it small); 0.18.28c: 64 MiB - the bridge would not carry the 256 MiB parts
#endif
namespace afwcap {
static int nCap = 0; static volatile LONG writing = 0; static ID3D12Resource *refImg[4] = {};   /* 0.18.58 R3-5: [eye + 2 x k] - k 0 resolve 1, k 1 resolve 3 */ static u32 refW = 0, refH = 0; static DXGI_FORMAT refFmt = DXGI_FORMAT_UNKNOWN;
static std::vector<std::pair<ID3D12Resource*,u64>> pendingReadbacks;
static bool keyPrev = false; static u32 fileTick = 0;
static bool wanted() {
    const bool k = (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000) && (GetAsyncKeyState(VK_F9) & 0x8000);
    const bool edge = k && !keyPrev; keyPrev = k; if (edge) return true;
    if (++fileTick % 45u) return false;
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\afwcap.go", g_dir); if (GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) return false;
    DeleteFileW(p); return true; }
static u32 bppOf(u32 f) { return (f >= 9 && f <= 22) ? 8u : 4u; }   // R16G16B16A16 / R32G32 / R32G8X24 families: 8 bytes; everything the game publishes otherwise: 4
struct Snap { bool ok = false; GvSlot s{}; GvSlotX x{}; };   /* 0.18.62 x: the image's raw pose, anchor and grips (resolve 3's motion model and rule 2 in the capture, as live) */
static void snap(Snap out[2][3], u64 done) {
    for (int e = 0; e < 2; e++) for (int b = 0; b < 3; b++) { Snap &o = out[e][b]; o = Snap{}; GvSlot &src = S->slot[e][b]; GvSlot x{}; GvSlotX xx{};u32 epoch=0;
        u32 held=GV_TEXCOUNT;
        if(!gvRead(&src.seq,[&]{held=src.tex;}) || !borrowed_images::take(held)) continue;
        borrowed_images::use(held,true);
        const bool got = gvRead(&src.seq, [&] { x.tex = src.tex; x.gen = src.gen; x.fence = src.fence; x.frame = src.frame; x.pose = src.pose; memcpy(x.fov, src.fov, 16); x.flags = src.flags; x.ticket = src.ticket; x.dW = src.dW; x.dH = src.dH; x.dFrame = src.dFrame; x.dNear = src.dNear;  xx = S->slotX[e][b];epoch=S->slotEpoch[e][b]; });
        if (got && epoch==(u32)S->renderEpoch && x.tex==held && x.fence && x.fence <= done && (LONG)x.gen == texGen && x.tex < GV_TEXCOUNT && tex[x.tex] && dtex[x.tex] && x.dFrame == x.frame && x.dW && x.dH && !(x.flags & (GV_SLOT_FLAT | GV_SLOT_THEATER))) { o.ok = true; o.s = x; o.x = xx; } } }
static afw::Src srcOf(const GvSlot &s) { afw::Src r; r.tex = (int)s.tex; r.fence = s.fence; r.colour = tex[s.tex]; r.depth = dtex[s.tex]; r.cam.pose = s.pose; memcpy(r.cam.fov, s.fov, 16); r.cam.nearM = s.dNear; r.cam.dW = s.dW; r.cam.dH = s.dH; r.cam.moveBit = (s.flags & GV_SLOT_MOVEBIT) != 0; r.cam.heroBit = (s.flags & GV_SLOT_HEROBIT) != 0; /* 0.18.60 audit 2317 FIX 1a/b: as live - the layer and resolve 3's drawn mask need it */ return r; }
struct Job { std::vector<uint8_t> buf; wchar_t path[MAX_PATH]; };
static DWORD WINAPI writer(void *p) {   // 0.18.28b in parts of at most 256 MiB: <path>, <path>.1, <path>.2 ... (tools/afwscore joins them)
    Job *j = (Job *)p; const size_t kPart = AFWCAP_PART; bool ok = true; int parts = 0;
    size_t at = 0; do { wchar_t pp[MAX_PATH + 8]; if (parts) swprintf(pp, MAX_PATH + 8, L"%ls.%d", j->path, parts); else wcscpy(pp, j->path);
        const size_t n = std::min(kPart, j->buf.size() - at); FILE *f = _wfopen(pp, L"wb"); if (!f || fwrite(j->buf.data() + at, 1, n, f) != n) ok = false; if (f) fclose(f); at += n; parts++; } while (at < j->buf.size());
    logf("AFW capture: %ls - %s (%.1f MB in %d part%s)", j->path, ok ? "written" : "WRITE FAILED", j->buf.size() / 1048576.0, parts, parts == 1 ? "" : "s"); delete j; InterlockedExchange(&writing, 0); return 0; }
// 0.18.28c (owner: "I refuse to capture again"): at start, captures written in parts bigger than AFWCAP_PART (0.18.28 / 0.18.28b) are written again as
// afwcap_<n>_s.bin (+ .1, .2 ...) in parts of AFWCAP_PART. Explicit offline utility only:
// preserve the originals and any existing split destination, including partial copies.
static DWORD WINAPI resplitThread(void *) {
    int done = 0;
    for (int n = 0; n < 200; n++) { wchar_t base[MAX_PATH]; swprintf(base, MAX_PATH, L"%ls\\afwcap_%d.bin", g_dir, n); if (GetFileAttributesW(base) == INVALID_FILE_ATTRIBUTES) continue;
        std::vector<std::wstring> parts; bool big = false; for (int k = 0;; k++) { wchar_t pp[MAX_PATH + 8]; if (k) swprintf(pp, MAX_PATH + 8, L"%ls.%d", base, k); else wcscpy(pp, base);
            WIN32_FILE_ATTRIBUTE_DATA fa; if (!GetFileAttributesExW(pp, GetFileExInfoStandard, &fa)) break; const u64 sz = ((u64)fa.nFileSizeHigh << 32) | fa.nFileSizeLow; if (sz > AFWCAP_PART) big = true; parts.push_back(pp); }
        if (!big) continue;
        Job *j = new Job; bool ok = true; for (auto &pp : parts) { FILE *f = _wfopen(pp.c_str(), L"rb"); if (!f) { ok = false; break; } _fseeki64(f, 0, SEEK_END); const long long sz = _ftelli64(f); _fseeki64(f, 0, SEEK_SET);
            const size_t o = j->buf.size(); j->buf.resize(o + (size_t)sz); if (fread(j->buf.data() + o, 1, (size_t)sz, f) != (size_t)sz) ok = false; fclose(f); if (!ok) break; }
        if (!ok || j->buf.size() < 8 || memcmp(j->buf.data(), "GVAFWCAP", 8)) { logf("AFW capture: %ls could not be read again - left as it is", base); delete j; continue; }
        swprintf(j->path, MAX_PATH, L"%ls\\afwcap_%d_s.bin", g_dir, n);
        wchar_t existing[MAX_PATH + 8]; swprintf(existing, MAX_PATH + 8, L"%ls*", j->path);
        WIN32_FIND_DATAW found{}; HANDLE search=FindFirstFileW(existing,&found);
        if(search!=INVALID_HANDLE_VALUE) { FindClose(search); logf("AFW capture: %ls already has split output - all files kept",base); delete j; continue; }
        const size_t kPart = AFWCAP_PART; int np = 0; size_t at = 0; do { wchar_t pp[MAX_PATH + 8]; if (np) swprintf(pp, MAX_PATH + 8, L"%ls.%d", j->path, np); else wcscpy(pp, j->path);
            const size_t m = std::min(kPart, j->buf.size() - at); FILE *f = _wfopen(pp, L"wb"); if (!f || fwrite(j->buf.data() + at, 1, m, f) != m) ok = false; if (f) fclose(f); at += m; np++; } while (at < j->buf.size() && ok);
        if (ok) { done++; logf("AFW capture: %ls copied as %ls in %d parts of at most %u MiB (originals retained)", base, j->path, np, (unsigned)(AFWCAP_PART >> 20)); }
        else logf("AFW capture: %ls - writing it again FAILED (the original is kept)", base);
        delete j; }
    if (done) logf("AFW capture: %d earlier capture(s) written again in smaller parts", done);
    return 0; }
// after the frame's own command list was submitted. v: the headset views located for this frame
static void take(const XrView v[2], DXGI_FORMAT outFmt) {
    if (InterlockedCompareExchange(&writing, 1, 0) != 0) { logf("AFW capture: the previous one is still being written - skipped"); return; }
    for(auto it=pendingReadbacks.begin();it!=pendingReadbacks.end();) {
        if(ownFence->GetCompletedValue()>=it->second) {it->first->Release();it=pendingReadbacks.erase(it);} else ++it;
    }
    auto fail = [](const char *why) { logf("AFW capture: %s - none taken", why); InterlockedExchange(&writing, 0); };
    if (!gameFence || texGen <= 0 || !texW || !texH) return fail("no game images");
    if(!afw::gpuIdle()) return fail("GPU still busy"); const u64 done = gameFence->GetCompletedValue(); Snap sn[2][3]; snap(sn, done);
    // the images
    struct Im { int e, b; GvSlot s; GvSlotX x; ID3D12Resource *c, *z, *v; D3D12_PLACED_SUBRESOURCE_FOOTPRINT fc, fz, fv; u32 cFmt, zFmt, zW, zH, vW, vH; };   // 0.18.32 v: the motion vectors (W2)
    std::vector<Im> im; for (int e = 0; e < 2; e++) for (int b = 0; b < 3; b++) if (sn[e][b].ok) { Im x{}; x.e = e; x.b = b; x.s = sn[e][b].s; x.x = sn[e][b].x; x.c = tex[x.s.tex]; x.z = dtex[x.s.tex]; x.v = (mtex[x.s.tex] && S->mvFrame[x.s.tex] == x.s.frame && S->mvW[x.s.tex] && S->mvH[x.s.tex]) ? mtex[x.s.tex] : nullptr; x.vW = x.v ? S->mvW[x.s.tex] : 0; x.vH = x.v ? S->mvH[x.s.tex] : 0; im.push_back(x); }
    if (im.empty()) return fail("no complete eye image with depth");
    // the references: eye e native at frame f (T) with the other eye's image of the same frame (A) and its own older one (B, the newest older)
    struct Rf { int e, a, b, t; int res = 1; int lay = 0; uint32_t policy = 0; CapRefX x{}; };   /* 0.18.62 x: the held source's two records, the model's reason, the grips (the trailer) */   /* 0.18.60 lay: 0 no layer drawn, 1 drawn, 2 drawn but its record changed during the capture (torn) */ std::vector<Rf> rf;
    for (int e = 0; e < 2; e++) { int bt = -1, ba = -1;
        for (int i = 0; i < (int)im.size(); i++) if (im[i].e == e) for (int j = 0; j < (int)im.size(); j++) if (im[j].e == 1 - e && im[j].s.frame == im[i].s.frame && (bt < 0 || (int)(im[i].s.frame - im[bt].s.frame) > 0)) { bt = i; ba = j; }
        if (bt < 0) continue; int bb = -1;
        for (int i = 0; i < (int)im.size(); i++) if (im[i].e == e && (int)(im[bt].s.frame - im[i].s.frame) > 0 && (bb < 0 || (int)(im[i].s.frame - im[bb].s.frame) > 0)) bb = i;
        rf.push_back({e, ba, bb, bt, 1, 0}); if (afw::psoR3 && afw::psoS3 && bb >= 0) rf.push_back({e, ba, bb, bt, 3, 0}); }   // 0.18.58 R3-5: the same inputs through resolve 1 AND resolve 3 (GPU against GPU, the shaders as shipped)
    const bool okInit = afw::init(outFmt); if (okInit) afw::views(texGen, tex, dtex, texFmt, mtex);
    if (!okInit) rf.clear();
    if (!rf.empty() && (refW != texW || refH != texH || refFmt != outFmt || !refImg[0])) {
        for (auto &r : refImg) if (r) { r->Release(); r = nullptr; }
        D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_DEFAULT; D3D12_RESOURCE_DESC d{}; d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; d.Width = texW; d.Height = texH; d.DepthOrArraySize = 1; d.MipLevels = 1; d.Format = outFmt; d.SampleDesc.Count = 1; d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        for (auto &r : refImg) if (FAILED(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&r)))) r = nullptr;   // 4: eye x resolve
        refW = texW; refH = texH; refFmt = outFmt; }
    // today's GPU warp of each reference (each in its own list: the constant blocks of a ring slot are reused per list)
    std::vector<int> refOk(rf.size(), 0);
    std::vector<std::array<float, 88>> refK(rf.size());
    for (size_t i = 0; i < rf.size(); i++) { Rf &r = rf[i]; const int ri = r.e + (r.res == 3 ? 2 : 0); if (!refImg[ri]) continue;
        afw::Src A = srcOf(im[r.a].s), B; if (r.b >= 0) B = srcOf(im[r.b].s);
        r.x = CapRefX{}; r.x.reason = 0xFFFFFFFFu; r.x.reserved[0] = (uint32_t)g_afwR3Grid; memcpy(&r.x.reserved[1], &g_afwR3Early, 4); r.x.reserved[2] = 0x52333838u;   /* 0.18.70 R3-8: the seed grid and the refinement early-out the capture's resolve 3 ran with ('R388') */ if (r.b >= 0) { memcpy(r.x.bOwn.q, im[r.b].s.pose.q, 16); memcpy(r.x.bOwn.p, im[r.b].s.pose.p, 12); r.x.bUsed = r.x.bOwn; }
        afw::grips.mask = 0;
        if (r.res == 3 && r.b >= 0) {   // 0.18.62 R3-5 (audit 2317 note 6h): resolve 3's motion model and rule 2's grips in the capture, as live (host.cpp:815)
            auto sh = [](const Im &m) { Shown o; o.valid = true; o.tex = m.s.tex; o.frame = m.s.frame; o.fence = m.s.fence; o.pose = m.s.pose; memcpy(o.fov, m.s.fov, 16); o.flags = m.s.flags; o.ticket = m.s.ticket; o.dW = m.s.dW; o.dH = m.s.dH; o.dFrame = m.s.dFrame; o.dNear = m.s.dNear;
                o.raw = m.x.raw; memcpy(o.ancO, m.x.ancO, 12); memcpy(o.ancL, m.x.ancL, 36); o.ancOk = m.x.ancOk; o.rebFrame = m.x.rebFrame; o.imgPose = m.s.pose; o.imgFrame = m.s.frame; o.imgFlags = m.s.flags; o.grip[0] = m.x.grip[0]; o.grip[1] = m.x.grip[1]; o.gripOk = m.x.gripOk;o.handsStill=m.x.gripPad!=0; return o; };
            const Shown sa = sh(im[r.a]), sb = sh(im[r.b]); int why = -1; r3m::choose(sa, sb, im[r.t].s.pose, g_afwRebaseH != 0, B.cam.pose, &why, false); r.x.reason = (u32)why;
            memcpy(r.x.bUsed.q, B.cam.pose.q, 16); memcpy(r.x.bUsed.p, B.cam.pose.p, 12);
            if (g_afwGrips) r3m::grips(sa, A.cam.pose, sb, B.cam.pose, afw::grips, false);
            r.x.reserved[3]=afw::grips.still?1u:0u;r.x.gripMask = afw::grips.mask; r.x.reach = B.cam.heroBit ? 1.2f : 0.3f; memcpy(r.x.gq, afw::grips.q, sizeof r.x.gq); memcpy(r.x.ga, afw::grips.a, sizeof r.x.ga); memcpy(r.x.gb, afw::grips.b, sizeof r.x.gb); }
        // 0.18.58 R3-5: the game's native hero layer rendered with A's image for this eye (as live) - the capture judges the hands as the headset shows them
        afw::HSrc HS; const afw::HSrc *hsp = nullptr;
        int layI = -1; u64 layFence = 0; u32 layTex = 0;
        if (g_afwNativeHands && layOpen) for (int li = 0; li < GV_LAYCOUNT && !hsp; li++) { GvLayer x{}; GvLayer &src = S->layer[li]; if (!gvRead(&src.seq, [&] { x = src; })) continue;
            const u32 held=x.tex; if(held>=GV_LAYCOUNT || !borrowed_images::take(GV_TEXCOUNT+held)) continue;
            borrowed_images::use(GV_TEXCOUNT+held,true);
            if(!gvRead(&src.seq,[&]{x=src;}) || x.tex!=held) continue; layI = li; layFence = x.fence; layTex = x.tex;
            if (x.fence == im[r.a].s.fence && (LONG)x.gen == texGen && x.eyeB == (u32)r.e && (x.flags & GV_LAYER_HERO) && x.tex < GV_LAYCOUNT && ltex[x.tex] && x.w && x.h) { HS.tex = ltex[x.tex]; HS.cam.pose = x.poseB; memcpy(HS.cam.fov, x.fovB, 16); HS.cam.nearM = x.nearM; HS.cam.dW = x.w; HS.cam.dH = x.h; hsp = &HS; } }
        const float agree = S->afwAgree > 0.0f && S->afwAgree < 1.0f ? S->afwAgree : 0.03f; afw::capKOk[r.e] = false;
        const int resWas = g_afwResolve; g_afwResolve = r.res; r.policy = g_r3Policy.disabled;
        auto *c = beginCl(); afw::lastKey[r.e].ok = false;
        const u64 hw0 = afw::nHeroWarps, d0 = afw::r3::nDraw;   // 0.18.60 audit 2317 FIX 1: what the warp really drew, not what was found
        refOk[i] = afw::warp(c, ring, r.e, A, B, im[r.t].s.pose, im[r.t].s.fov, refImg[ri], texW, texH, agree, (int)S->afwDebug, false, hsp) && afw::capKOk[r.e];
        submitCl(); const bool complete=afw::gpuIdle(); afw::lastKey[r.e].ok = false; g_afwResolve = resWas; memcpy(refK[i].data(), afw::capK[r.e], sizeof(float) * 88); afw::grips.mask = 0;
        if(!complete) return fail("GPU reference incomplete");
        r.lay = afw::nHeroWarps != hw0 ? 1 : 0;
        if (r.lay && layI >= 0) { GvLayer x{}; GvLayer &src = S->layer[layI]; const bool rd = gvRead(&src.seq, [&] { x = src; }); if (!rd || x.fence != layFence || x.tex != layTex) r.lay = 2; }   // the game overwrote the layer while it was used
        if (refOk[i] && r.res == 3 && afw::r3::nDraw == d0) { refOk[i] = 0; logf("AFW capture: eye %d's resolve 3 reference refused (no seed draw - afw_anchor_rebase 0, no B or no seed maps): not stored as resolve 3", r.e); }
        if (r.lay == 2) logf("AFW capture: eye %d resolve %d - the hero layer's record changed while the reference was drawn (torn; afwscore warns)", r.e, r.res); }
    // 0.18.28b (owner's first captures: 444 MB each - the transfer takes 400 MB at most): with references, only the images they use are kept
    { std::vector<int> keep(im.size(), 0); bool any = false; for (size_t i = 0; i < rf.size(); i++) if (refOk[i]) { any = true; keep[rf[i].a] = keep[rf[i].t] = 1; if (rf[i].b >= 0) keep[rf[i].b] = 1; }
      if (any) { std::vector<int> map(im.size(), -1); std::vector<Im> k2; for (size_t i = 0; i < im.size(); i++) if (keep[i]) { map[i] = (int)k2.size(); k2.push_back(im[i]); }
          for (auto &r : rf) { r.a = r.a >= 0 ? map[r.a] : -1; r.b = r.b >= 0 ? map[r.b] : -1; r.t = r.t >= 0 ? map[r.t] : -1; } im.swap(k2); } }
    // the readback: every image's colour and depth, every reference's result
    ID3D12Resource *rb = nullptr; u64 total = 0;
    auto place = [&](ID3D12Resource *r, D3D12_PLACED_SUBRESOURCE_FOOTPRINT &fp) { const D3D12_RESOURCE_DESC d = r->GetDesc(); UINT rows; UINT64 rowB, tot; total = (total + 511) & ~511ull; dev->GetCopyableFootprints(&d, 0, 1, total, &fp, &rows, &rowB, &tot); total += tot; };
    for (auto &x : im) { place(x.c, x.fc); place(x.z, x.fz); x.cFmt = (u32)x.c->GetDesc().Format; x.zFmt = (u32)x.z->GetDesc().Format; x.zW = (u32)x.z->GetDesc().Width; x.zH = x.z->GetDesc().Height; if (x.v) place(x.v, x.fv); }
    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> fr(rf.size()); for (size_t i = 0; i < rf.size(); i++) if (refOk[i]) place(refImg[rf[i].e + (rf[i].res == 3 ? 2 : 0)], fr[i]);
    rb = afw::buffer(D3D12_HEAP_TYPE_READBACK, total, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_FLAG_NONE);
    if (!rb) return fail("readback buffer");
    { auto *c = beginCl();
      for (auto &x : im) { D3D12_TEXTURE_COPY_LOCATION d1{rb, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}}, s1{x.c, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}; d1.PlacedFootprint = x.fc; c->CopyTextureRegion(&d1, 0, 0, 0, &s1, nullptr);
          D3D12_TEXTURE_COPY_LOCATION d2{rb, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}}, s2{x.z, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}; d2.PlacedFootprint = x.fz; c->CopyTextureRegion(&d2, 0, 0, 0, &s2, nullptr);
          if (x.v) { D3D12_TEXTURE_COPY_LOCATION d3{rb, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}}, s3{x.v, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}; d3.PlacedFootprint = x.fv; c->CopyTextureRegion(&d3, 0, 0, 0, &s3, nullptr); } }
      for (size_t i = 0; i < rf.size(); i++) if (refOk[i]) { ID3D12Resource *r = refImg[rf[i].e + (rf[i].res == 3 ? 2 : 0)]; D3D12_RESOURCE_BARRIER b = barrier(r, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE); c->ResourceBarrier(1, &b);
          D3D12_TEXTURE_COPY_LOCATION d1{rb, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}}, s1{r, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}; d1.PlacedFootprint = fr[i]; c->CopyTextureRegion(&d1, 0, 0, 0, &s1, nullptr);
          std::swap(b.Transition.StateBefore, b.Transition.StateAfter); c->ResourceBarrier(1, &b); }
      submitCl(); if(!afw::gpuIdle()) { pendingReadbacks.push_back({rb,ownVal[ring]}); return fail("GPU readback incomplete; buffer retained until completion"); } }
    // an image whose slot changed while it was read may be torn
    Snap after[2][3]; snap(after, gameFence->GetCompletedValue());
    for (auto &x : im) { const Snap &a = after[x.e][x.b]; x.s.seq = a.ok && a.s.fence == x.s.fence && a.s.tex == x.s.tex ? 1 : 0; }
    // the file
    Job *j = new Job; CapHdr h{}; memcpy(h.magic, "GVAFWCAP", 8); h.ver = 1; h.nImg = (u32)im.size(); u32 nr = 0; for (int o : refOk) nr += o ? 1u : 0u; h.nRef = nr;
    h.texW = texW; h.texH = texH; h.texFmt = (u32)texFmt; h.mode = S->mode; h.afwOn = (u32)S->afwOn; h.afwDebug = (u32)S->afwDebug; h.fixedEye = (u32)g_afwFixedEye; h.agree = S->afwAgree; h.outFmt = (u32)outFmt; h.hostVer = 1800u + (u32)atoi(strstr(HOST_VERSION, "0.18.") ? strstr(HOST_VERSION, "0.18.") + 5 : "0");   /* 0.18.62 audit 0018 note 6f: from HOST_VERSION, not a constant */
    for (int e = 0; e < 2; e++) { const XrPosef &p = v[e].pose; h.view[e] = {{p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w}, {p.position.x, p.position.y, p.position.z}}; h.vfov[e][0] = v[e].fov.angleLeft; h.vfov[e][1] = v[e].fov.angleRight; h.vfov[e][2] = v[e].fov.angleUp; h.vfov[e][3] = v[e].fov.angleDown; }
    auto put = [&](const void *p, size_t n) { const uint8_t *b = (const uint8_t *)p; j->buf.insert(j->buf.end(), b, b + n); };
    put(&h, sizeof h);
    for (auto &x : im) { CapImg c{}; c.eye = (u32)x.e; c.buf = (u32)x.b; c.tex = x.s.tex; c.frame = x.s.frame; c.fence = x.s.fence; memcpy(c.pose.q, x.s.pose.q, 16); memcpy(c.pose.p, x.s.pose.p, 12); memcpy(c.fov, x.s.fov, 16);
        c.dW = x.s.dW; c.dH = x.s.dH; c.dFrame = x.s.dFrame; c.dNear = x.s.dNear; c.flags = x.s.flags; c.ticket = x.s.ticket; c.ok = (u32)x.s.seq; c.cW = x.fc.Footprint.Width; c.cH = x.fc.Footprint.Height; c.cFmt = x.cFmt; c.zW = x.zW; c.zH = x.zH; c.zFmt = x.zFmt; if (x.v) { c.mvW = x.vW; c.mvH = x.vH; c.mvFmt = (u32)DXGI_FORMAT_R16G16_FLOAT; c.mvBpp = 4; c.mvSpan = S->mvSpan; } put(&c, sizeof c); }
    std::vector<int> idx(im.size()); for (size_t i = 0; i < im.size(); i++) idx[i] = (int)i;
    for (size_t i = 0; i < rf.size(); i++) if (refOk[i]) { CapRef c{}; c.dstEye = rf[i].e; c.imgA = rf[i].a; c.imgB = rf[i].b; c.imgT = rf[i].t; c.W = texW; c.H = texH; c.fmt = (u32)outFmt; c.hasB = rf[i].b >= 0; memcpy(c.k, refK[i].data(), sizeof c.k); c.reserved[0] = (u32)rf[i].res; c.reserved[1] = (u32)rf[i].lay; c.reserved[3] = 0x50335231u; c.reserved[4] = rf[i].policy; /* P3R1: exact resolve policy used for this reference */ c.reserved[2] = (g_afwTSkipMoving && rf[i].b>=0 && (im[rf[i].b].s.flags & GV_SLOT_MOVEBIT)) ? 1u : 0u; put(&c, sizeof c); }   /* 0.18.58 reserved[0] the resolve, [1] the hero layer drawn (0.18.60: 2 = torn) */
    uint8_t *m = nullptr; D3D12_RANGE rr{0, (SIZE_T)total};
    if (FAILED(rb->Map(0, &rr, (void **)&m)) || !m) { rb->Release(); delete j; return fail("map"); }
    auto rows = [&](const D3D12_PLACED_SUBRESOURCE_FOOTPRINT &fp, u32 w, u32 hgt) { const size_t rowB = (size_t)w * bppOf((u32)fp.Footprint.Format); for (u32 y = 0; y < hgt; y++) put(m + fp.Offset + (size_t)y * fp.Footprint.RowPitch, rowB); };
    for (auto &x : im) { rows(x.fc, x.fc.Footprint.Width, x.fc.Footprint.Height); rows(x.fz, x.zW, x.zH); if (x.v) rows(x.fv, x.vW, x.vH); }
    for (size_t i = 0; i < rf.size(); i++) if (refOk[i]) rows(fr[i], texW, texH);
    D3D12_RANGE wr{0, 0}; rb->Unmap(0, &wr); rb->Release();
    { CapTrailer tr{}; memcpy(tr.magic, "GVCAPRC2", 8); tr.nRef = nr; tr.ver = 1; put(&tr, sizeof tr); for (size_t i = 0; i < rf.size(); i++) if (refOk[i]) put(&rf[i].x, sizeof rf[i].x); }   // 0.18.62 the held source's two records + grips
    for (;; nCap++) { swprintf(j->path, MAX_PATH, L"%ls\\afwcap_%d.bin", g_dir, nCap); if (GetFileAttributesW(j->path) == INVALID_FILE_ATTRIBUTES) break; }   /* 0.18.28b never over an earlier one */ nCap++;
    logf("AFW capture %d: %u images, %u references (mode %u, afwOn %u%s)", nCap - 1, h.nImg, h.nRef, h.mode, h.afwOn, h.nRef ? "" : " - no same-frame pair: images only (the metric needs AFW off / xr=4 for a reference)");
    HANDLE t = CreateThread(nullptr, 0, writer, j, 0, nullptr); if (t) CloseHandle(t); else writer(j); }
} // namespace afwcap
