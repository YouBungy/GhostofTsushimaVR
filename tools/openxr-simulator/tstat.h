// tstat.h - GoTVR addition to the OpenXR Simulator (MIT, like the simulator):
// a temporal-stability capture over N consecutive composed preview frames.
//
// Drive it by writing <data dir>\tstat_command.json:  {"id": "a1", "frames": 180}
// When the frames are in, it writes into the data dir:
//   tstat_<id>.json      per-eye mean |luma change| between consecutive fresh frames, per-eye mean
//                        per-pixel standard deviation, per-frame per-eye mean luma (to see one eye
//                        going dark / bright for a frame), frames skipped by the mirror
//   tstat_<id>_diff.bmp  mean |luma change| per pixel (x8, grey) - shimmer, crawling shadows, flicker
//   tstat_<id>_mean.bmp  the mean image (what a still view converges to)
//   tstat_<id>_max.bmp   the largest single-frame |luma change| per pixel (x2) - one-frame flashes
// The view is split in two halves (side-by-side layout: left half = left eye).
#pragma once
#include <windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include "json.h"

namespace tstat {

struct State {
    bool active = false;
    std::string id;
    uint32_t want = 0, got = 0, w = 0, h = 0, skipped = 0;
    uint64_t lastFrame = 0;
    std::vector<uint8_t> prev, prevRgb;
    std::vector<float> sumAbs, sumL, sumL2, maxAbs;
    std::vector<double> sumR, sumG, sumB;
    std::vector<float> meanEye[2];
    uint32_t nDiff = 0;
    ULONGLONG lastPoll = 0;
};
inline State& S() { static State s; return s; }

inline uint8_t Luma(const uint8_t* bgra) { return (uint8_t)((19u * bgra[0] + 183u * bgra[1] + 54u * bgra[2]) >> 8); }

inline void WriteGreyBmp(const std::string& path, const std::vector<float>& v, uint32_t w, uint32_t h, float scale) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") != 0 || !f) return;
    const uint32_t row = (w * 3 + 3) & ~3u, size = 54 + row * h;
    uint8_t hd[54] = {'B', 'M'}; memcpy(hd + 2, &size, 4); uint32_t off = 54, hs = 40; memcpy(hd + 10, &off, 4); memcpy(hd + 14, &hs, 4);
    int32_t ww = (int32_t)w, hh = -(int32_t)h; memcpy(hd + 18, &ww, 4); memcpy(hd + 22, &hh, 4); uint16_t pl = 1, bpp = 24; memcpy(hd + 26, &pl, 2); memcpy(hd + 28, &bpp, 2);
    fwrite(hd, 1, 54, f); std::vector<uint8_t> line(row, 0);
    for (uint32_t y = 0; y < h; ++y) { for (uint32_t x = 0; x < w; ++x) { float g = v[(size_t)y * w + x] * scale; uint8_t b = (uint8_t)(g < 0 ? 0 : g > 255 ? 255 : g); line[x * 3] = line[x * 3 + 1] = line[x * 3 + 2] = b; } fwrite(line.data(), 1, row, f); }
    fclose(f);
}
inline void WriteMeanBmp(const std::string& path, State& s) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") != 0 || !f) return;
    const uint32_t w = s.w, h = s.h, row = (w * 3 + 3) & ~3u, size = 54 + row * h;
    uint8_t hd[54] = {'B', 'M'}; memcpy(hd + 2, &size, 4); uint32_t off = 54, hs = 40; memcpy(hd + 10, &off, 4); memcpy(hd + 14, &hs, 4);
    int32_t ww = (int32_t)w, hh = -(int32_t)h; memcpy(hd + 18, &ww, 4); memcpy(hd + 22, &hh, 4); uint16_t pl = 1, bpp = 24; memcpy(hd + 26, &pl, 2); memcpy(hd + 28, &bpp, 2);
    fwrite(hd, 1, 54, f); std::vector<uint8_t> line(row, 0); const double n = s.got ? (double)s.got : 1.0;
    for (uint32_t y = 0; y < h; ++y) { for (uint32_t x = 0; x < w; ++x) { const size_t i = (size_t)y * w + x; line[x * 3] = (uint8_t)(s.sumB[i] / n); line[x * 3 + 1] = (uint8_t)(s.sumG[i] / n); line[x * 3 + 2] = (uint8_t)(s.sumR[i] / n); } fwrite(line.data(), 1, row, f); }
    fclose(f);
}

inline void Finish(const std::string& dir) {
    State& s = S(); const uint32_t w = s.w, h = s.h, half = w / 2;
    double abs[2] = {0, 0}, sd[2] = {0, 0}; uint64_t cnt[2] = {0, 0};
    std::vector<float> meanAbs((size_t)w * h, 0.0f);
    for (uint32_t y = 0; y < h; ++y) for (uint32_t x = 0; x < w; ++x) {
        const size_t i = (size_t)y * w + x; const int e = x < half ? 0 : 1;
        const float ma = s.nDiff ? s.sumAbs[i] / (float)s.nDiff : 0.0f; meanAbs[i] = ma;
        const double m = s.sumL[i] / s.got, v = s.sumL2[i] / s.got - m * m;
        abs[e] += ma; sd[e] += v > 0 ? std::sqrt(v) : 0.0; cnt[e]++; }
    const std::string base = dir + "\\tstat_" + s.id;
    WriteGreyBmp(base + "_diff.bmp", meanAbs, w, h, 8.0f);
    WriteGreyBmp(base + "_max.bmp", s.maxAbs, w, h, 2.0f);
    WriteMeanBmp(base + "_mean.bmp", s);
    FILE* f = nullptr;
    if (fopen_s(&f, (base + ".json.tmp").c_str(), "w") == 0 && f) {
        fprintf(f, "{\n  \"id\": \"%s\",\n  \"frames\": %u,\n  \"diffs\": %u,\n  \"skipped\": %u,\n  \"width\": %u,\n  \"height\": %u,\n", s.id.c_str(), s.got, s.nDiff, s.skipped, w, h);
        fprintf(f, "  \"meanAbsDiffLeft\": %.4f,\n  \"meanAbsDiffRight\": %.4f,\n  \"meanStdLeft\": %.4f,\n  \"meanStdRight\": %.4f,\n",
                cnt[0] ? abs[0] / cnt[0] : 0.0, cnt[1] ? abs[1] / cnt[1] : 0.0, cnt[0] ? sd[0] / cnt[0] : 0.0, cnt[1] ? sd[1] / cnt[1] : 0.0);
        for (int e = 0; e < 2; e++) { fprintf(f, "  \"meanLuma%s\": [", e ? "Right" : "Left"); for (size_t k = 0; k < s.meanEye[e].size(); k++) fprintf(f, "%s%.2f", k ? "," : "", s.meanEye[e][k]); fprintf(f, "]%s\n", e ? "" : ","); }
        fprintf(f, "}\n"); fclose(f);
        MoveFileExA((base + ".json.tmp").c_str(), (base + ".json").c_str(), MOVEFILE_REPLACE_EXISTING);
    }
    s.active = false; s.prev.clear(); s.sumAbs.clear(); s.sumL.clear(); s.sumL2.clear(); s.maxAbs.clear(); s.sumR.clear(); s.sumG.clear(); s.sumB.clear();
}

// called with every fresh composed preview readback (BGRA rows, pitchBytes apart)
inline void OnFrame(const std::string& dir, const uint8_t* bgra, uint32_t w, uint32_t h, uint32_t pitchBytes, uint64_t frame, bool fresh) {
    State& s = S();
    if (!s.active) {
        const ULONGLONG now = GetTickCount64(); if (now - s.lastPoll < 250) return; s.lastPoll = now;
        const std::string cmd = dir + "\\tstat_command.json"; FILE* f = nullptr;
        if (fopen_s(&f, cmd.c_str(), "r") != 0 || !f) return;
        char buf[256]; size_t n = fread(buf, 1, sizeof buf - 1, f); buf[n] = 0; fclose(f); DeleteFileA(cmd.c_str());
        json::Object o(buf); if (!o.valid()) return;
        s.id = o.string("id", "t"); for (char& c : s.id) if (!isalnum((unsigned char)c) && c != '-') c = '-';
        s.want = (uint32_t)o.number("frames", 120.0); if (s.want < 2) s.want = 2; if (s.want > 2000) s.want = 2000;
        s.got = 0; s.nDiff = 0; s.skipped = 0; s.w = w; s.h = h; s.lastFrame = 0; s.meanEye[0].clear(); s.meanEye[1].clear();
        const size_t px = (size_t)w * h; s.prev.assign(px, 0); s.sumAbs.assign(px, 0); s.sumL.assign(px, 0); s.sumL2.assign(px, 0); s.maxAbs.assign(px, 0);
        s.sumR.assign(px, 0); s.sumG.assign(px, 0); s.sumB.assign(px, 0); s.active = true;
    }
    if (!fresh || !bgra) return;
    if (w != s.w || h != s.h) { s.active = false; return; }   // window resized: abandoned
    if (s.got && frame != s.lastFrame + 1) s.skipped += (uint32_t)(frame > s.lastFrame ? frame - s.lastFrame - 1 : 0);
    const bool haveDiff = s.got > 0 && frame == s.lastFrame + 1;   // only consecutive frames feed the change map
    s.lastFrame = frame; const uint32_t half = w / 2; double me[2] = {0, 0};
    for (uint32_t y = 0; y < h; ++y) {
        const uint8_t* row = bgra + (size_t)y * pitchBytes;
        for (uint32_t x = 0; x < w; ++x) {
            const size_t i = (size_t)y * w + x; const uint8_t* p = row + (size_t)x * 4; const uint8_t l = Luma(p);
            if (haveDiff) { const float d = (float)std::abs((int)l - (int)s.prev[i]); s.sumAbs[i] += d; if (d > s.maxAbs[i]) s.maxAbs[i] = d; }
            s.prev[i] = l; s.sumL[i] += l; s.sumL2[i] += (float)l * (float)l; s.sumB[i] += p[0]; s.sumG[i] += p[1]; s.sumR[i] += p[2];
            me[x < half ? 0 : 1] += l; } }
    if (haveDiff) s.nDiff++;
    s.meanEye[0].push_back((float)(me[0] / ((double)half * h))); s.meanEye[1].push_back((float)(me[1] / ((double)(w - half) * h)));
    if (++s.got >= s.want) Finish(dir);
}

}  // namespace tstat
