// GoTVRHost, 25 Nov (Liam, PS VR2 on SteamVR, RTX 4070): the game's HDR makes its eye images R10G10B10A2 (format 24). They used to go to the
// headset in a format-24 swapchain, which the runtime shows as linear light - the picture he played with. OFXR's generator accepts only 8-bit
// eye images (d3d12_frame_synthesizer.cpp compatible_view_format: R8G8B8A8 / B8G8R8A8, else E_INVALIDARG), and SteamVR offers 8-bit only as
// _SRGB (R8G8B8A8_UNORM_SRGB / B8G8R8A8_UNORM_SRGB). Forcing the game to SDR instead made his picture far darker (the 18:45 video).
// The format-24 swapchain was wrong too: a runtime shows R10G10B10A2_UNORM as linear light, but an HDR R10G10B10A2 image is HDR10 - PQ
// (SMPTE ST 2084) with Rec.2020 primaries, the only HDR colour space DXGI allows for that format (DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020) -
// so his picture was washed out and too bright. Playbook ch09 "Tonemapping and gamma": identify what the source is, define the mapping
// explicitly in the blit, convert once. This shader decodes PQ to nits, converts Rec.2020 -> Rec.709, divides by the game's own paper white
// (Graphics\HDRPaperWhite, his 200 nits = SDR white), rolls highlights above 0.8 off smoothly to 1.0, and writes linear light through the sRGB
// render-target view (the hardware encodes once - the rule xrkey.h and the AFW warp follow). 8-bit eye images never come here.
// vr_hdr_eye_8bit = 0 in gotvr.ini (or any failure here) keeps the old format-24 swapchain.
#pragma once
#include <d3dcompiler.h>
#include "hdr_eye_decode.h"
namespace eyeblit {
static bool tried = false, ready = false; static DXGI_FORMAT psoFmt = DXGI_FORMAT_UNKNOWN;
static ID3D12RootSignature *rs = nullptr; static ID3D12PipelineState *pso = nullptr; static ID3D12DescriptorHeap *srv = nullptr; static u32 srvStep = 0; static LONG srvGen = -1;
static u64 nDrawn = 0; static float paperWhite = 200.0f;
// the game's own paper white (nits): HKCU\Software\Sucker Punch Productions\Ghost of Tsushima DIRECTOR'S CUT\Graphics, HDRPaperWhite (a float's bits)
static void readPaperWhite() {
    DWORD v = 0, cb = sizeof v, t = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Sucker Punch Productions\\Ghost of Tsushima DIRECTOR'S CUT\\Graphics", L"HDRPaperWhite", RRF_RT_REG_DWORD, &t, &v, &cb) == ERROR_SUCCESS) {
        float f; memcpy(&f, &v, 4); if (f >= 40.0f && f <= 1000.0f) paperWhite = f; }
    logf("HDR eye image: the game's paper white %.0f nits = the headset's normal white (HDRPaperWhite; 200 if unreadable)", paperWhite);
}
static bool tenBit(DXGI_FORMAT f) { return f == DXGI_FORMAT_R10G10B10A2_UNORM || f == DXGI_FORMAT_R10G10B10A2_TYPELESS; }
static const char kSrc[] =
    "Texture2D<float4> T : register(t0);\n"
    "cbuffer C : register(b0) { float paperWhite; };\n"
    "float4 vs(uint id : SV_VertexID) : SV_Position { float2 p = float2((id << 1) & 2, id & 2); return float4(p * float2(2, -2) + float2(-1, 1), 0, 1); }\n"
    GOTVR_HDR_EYE_HLSL
    "float4 ps(float4 p : SV_Position) : SV_Target { return eyeHDR(T.Load(int3(p.xy, 0)), paperWhite); }\n";
typedef HRESULT (WINAPI *FnCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO *, ID3DInclude *, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob **, ID3DBlob **);
static bool init(DXGI_FORMAT rtFmt) {
    if (ready && psoFmt == rtFmt) return true; if (tried && psoFmt == rtFmt) return false; tried = true; ready = false; psoFmt = rtFmt;
    if (pso) { pso->Release(); pso = nullptr; }
    HMODULE dc = LoadLibraryW(L"d3dcompiler_47.dll");
    struct CompilerModule { HMODULE module; ~CompilerModule() { if (module) FreeLibrary(module); } } compilerModule{dc};
    FnCompile comp = dc ? (FnCompile)(void *)GetProcAddress(dc, "D3DCompile") : nullptr;
    if (!comp) { logf("HDR eye image: d3dcompiler_47.dll not found -> the 10-bit swapchain as before"); return false; }
    ID3DBlob *vsb = nullptr, *psb = nullptr, *err = nullptr;
    if (FAILED(comp(kSrc, sizeof kSrc - 1, "eyeblit", nullptr, nullptr, "vs", "vs_5_0", 0, 0, &vsb, &err)) || FAILED(comp(kSrc, sizeof kSrc - 1, "eyeblit", nullptr, nullptr, "ps", "ps_5_0", 0, 0, &psb, &err))) {
        logf("HDR eye image: shader compile failed (%s) -> the 10-bit swapchain as before", err ? (const char *)err->GetBufferPointer() : "?"); if (err) err->Release(); if (vsb) vsb->Release(); return false; }
    if (!rs) {
        D3D12_DESCRIPTOR_RANGE rg{}; rg.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; rg.NumDescriptors = 1; rg.BaseShaderRegister = 0; rg.OffsetInDescriptorsFromTableStart = 0;
        D3D12_ROOT_PARAMETER rp[2]{}; rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[0].DescriptorTable.NumDescriptorRanges = 1; rp[0].DescriptorTable.pDescriptorRanges = &rg; rp[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; rp[1].Constants.ShaderRegister = 0; rp[1].Constants.Num32BitValues = 1; rp[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC rd{}; rd.NumParameters = 2; rd.pParameters = rp; ID3DBlob *sig = nullptr, *e2 = nullptr;
        if (FAILED(D3D12SerializeRootSignature(&rd, D3D_ROOT_SIGNATURE_VERSION_1, &sig, &e2)) || FAILED(dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&rs)))) {
            logf("HDR eye image: root signature failed -> the 10-bit swapchain as before"); if (sig) sig->Release(); if (e2) e2->Release(); vsb->Release(); psb->Release(); rs = nullptr; return false; }
        sig->Release();
    }
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{}; pd.pRootSignature = rs; pd.VS = {vsb->GetBufferPointer(), vsb->GetBufferSize()}; pd.PS = {psb->GetBufferPointer(), psb->GetBufferSize()};
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL; pd.SampleMask = 0xFFFFFFFFu;
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE; pd.RasterizerState.DepthClipEnable = TRUE;
    pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE; pd.NumRenderTargets = 1; pd.RTVFormats[0] = rtFmt; pd.SampleDesc.Count = 1;
    const HRESULT hr = dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso)); vsb->Release(); psb->Release();
    if (FAILED(hr)) { logf("HDR eye image: pipeline failed 0x%08lx -> the 10-bit swapchain as before", (unsigned long)hr); pso = nullptr; return false; }
    if (!srv) { D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.NumDescriptors = GV_TEXCOUNT; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        if (FAILED(dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&srv)))) { logf("HDR eye image: descriptor heap failed -> the 10-bit swapchain as before"); srv = nullptr; return false; }
        srvStep = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV); }
    readPaperWhite();
    ready = true; logf("HDR eye image: the game's 10-bit HDR10 eye image (PQ, Rec.2020) is decoded to light, Rec.709, its paper white as normal white, into an 8-bit sRGB swapchain (format %d) - OFXR's generator accepts it", (int)rtFmt); return true;
}
// the game's eye image -> the eye swapchain image (in RENDER_TARGET state); false = not done
static bool draw(ID3D12GraphicsCommandList *c, ID3D12Resource *src[], u32 srcIdx, LONG gen, D3D12_CPU_DESCRIPTOR_HANDLE rtv, u32 w, u32 h) {
    if (!ready || !pso || !src[srcIdx]) return false;
    if (srvGen != gen) { D3D12_CPU_DESCRIPTOR_HANDLE hh = srv->GetCPUDescriptorHandleForHeapStart();
        for (u32 i = 0; i < GV_TEXCOUNT; i++) if (src[i]) { D3D12_SHADER_RESOURCE_VIEW_DESC sd{}; sd.Format = DXGI_FORMAT_R10G10B10A2_UNORM; sd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; sd.Texture2D.MipLevels = 1;
            sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; dev->CreateShaderResourceView(src[i], &sd, {hh.ptr + (SIZE_T)i * srvStep}); }
        srvGen = gen; }
    c->SetGraphicsRootSignature(rs); c->SetPipelineState(pso); ID3D12DescriptorHeap *hp[] = {srv}; c->SetDescriptorHeaps(1, hp);
    D3D12_GPU_DESCRIPTOR_HANDLE g = srv->GetGPUDescriptorHandleForHeapStart(); g.ptr += (u64)srcIdx * srvStep; c->SetGraphicsRootDescriptorTable(0, g);
    c->SetGraphicsRoot32BitConstants(1, 1, &paperWhite, 0);
    c->OMSetRenderTargets(1, &rtv, FALSE, nullptr); D3D12_VIEWPORT vp{0, 0, (float)w, (float)h, 0, 1}; D3D12_RECT sr{0, 0, (LONG)w, (LONG)h}; c->RSSetViewports(1, &vp); c->RSSetScissorRects(1, &sr);
    c->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST); c->DrawInstanced(3, 1, 0, 0); nDrawn++;
    return true;
}
} // namespace eyeblit
