#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include "third_party/nis/NIS_SharpenConfig.h"

namespace dlss_sharpness {
#include "dlss_sharpness.inc"

// NVIDIA Image Scaling license travels with the standalone DLL as well as the source.
[[gnu::used]] static const char nisLicense[] = R"nis(The MIT License(MIT)

Copyright(c) 2022 NVIDIA CORPORATION & AFFILIATES. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files(the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and / or sell copies of
the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions :

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE AUTHORS OR
COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.)nis";

constexpr bool nativeDlss(int method, int aa) {
    return method == 1 || (method == 0 && aa == 4);
}

// Native profiles serialize in thousandths. The runtime setting can be a normalized float.
inline int nativeAmount(const void *field) {
    uint32_t bits;
    std::memcpy(&bits, field, sizeof bits);
    if (bits <= 1000) return static_cast<int>(bits) - 500;
    float normalized;
    std::memcpy(&normalized, field, sizeof normalized);
    if (!std::isnormal(normalized) || normalized < 0.0f || normalized > 1.0f) return 0;
    return static_cast<int>(std::lround(normalized * 1000.0f)) - 500;
}

inline int activeAmount(int amount, uint64_t lastSuccess, uint64_t now) {
    return lastSuccess && now - lastSuccess < 2000 ? amount : 0;
}

// The two halves of a native pair must agree, including during a graphics menu change.
struct PairAmount {
    uint32_t firstFrame = 0, firstEpoch = 0;
    int firstAmount = 0;
    bool haveFirst = false;

    int choose(int amount, bool paired, int phase, uint32_t frame, uint32_t epoch) {
        if (!paired) { haveFirst = false; return amount; }
        if (phase == 0) {
            firstFrame = frame;
            firstEpoch = epoch;
            firstAmount = amount;
            haveFirst = true;
            return amount;
        }
        return haveFirst && firstFrame + 1 == frame && firstEpoch == epoch ? firstAmount : 0;
    }
};

using Microsoft::WRL::ComPtr;
class Pass {
    ID3D12Device *device = nullptr;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    UINT width = 0, height = 0;
    HRESULT status = E_FAIL;
    ComPtr<ID3D12RootSignature> root;
    ComPtr<ID3D12PipelineState> pipeline;
    ComPtr<ID3D12DescriptorHeap> srv;
    ComPtr<ID3D12Resource> scratch;
    ComPtr<ID3D12Fence> lastFence;
    UINT64 lastUse = 0;

    HRESULT initialize() {
        HRESULT hr = device->CreateRootSignature(0, psCode, sizeof psCode, IID_PPV_ARGS(root.GetAddressOf()));
        if (FAILED(hr)) return hr;
        D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};
        desc.pRootSignature = root.Get();
        desc.VS = {vsCode, sizeof vsCode};
        desc.PS = {psCode, sizeof psCode};
        desc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        desc.SampleMask = ~0u;
        desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        desc.RasterizerState.DepthClipEnable = TRUE;
        desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        desc.NumRenderTargets = 1;
        desc.RTVFormats[0] = format;
        desc.SampleDesc.Count = 1;
        hr = device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(pipeline.GetAddressOf()));
        if (FAILED(hr)) return hr;

        D3D12_HEAP_PROPERTIES heap{};
        heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC texture{};
        texture.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        texture.Width = width;
        texture.Height = height;
        texture.DepthOrArraySize = texture.MipLevels = texture.SampleDesc.Count = 1;
        texture.Format = format;
        hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &texture,
            D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(scratch.GetAddressOf()));
        if (FAILED(hr)) return hr;
        D3D12_DESCRIPTOR_HEAP_DESC views{};
        views.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        views.NumDescriptors = 1;
        views.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        hr = device->CreateDescriptorHeap(&views, IID_PPV_ARGS(srv.GetAddressOf()));
        if (FAILED(hr)) return hr;
        device->CreateShaderResourceView(scratch.Get(), nullptr, srv->GetCPUDescriptorHandleForHeapStart());
        return S_OK;
    }

    static void transition(ID3D12GraphicsCommandList *cl, ID3D12Resource *image,
                           D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition = {image, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, before, after};
        cl->ResourceBarrier(1, &barrier);
    }

public:
    // A resize must not free a scratch image or a descriptor still in flight.
    // Caller uses its regular copy while the last submission finishes.
    HRESULT prepare(ID3D12Device *nextDevice, DXGI_FORMAT nextFormat, UINT w, UINT h) {
        if (nextDevice == device && nextFormat == format && w == width && h == height) return status;
        if (lastFence && lastFence->GetCompletedValue() < lastUse) return S_FALSE;
        *this = Pass{};
        device = nextDevice;
        format = nextFormat;
        width = w;
        height = h;
        status = initialize();
        return status;
    }

    // The existing publisher owns the direct queue and the write lease on destination.
    // Keep its original source and destination states for the mirror and overlays.
    void record(ID3D12GraphicsCommandList *cl, ID3D12Resource *source, ID3D12Resource *destination,
                D3D12_CPU_DESCRIPTOR_HANDLE rtv, int signedAmount, ID3D12Fence *fence, UINT64 signal) {
        D3D12_TEXTURE_COPY_LOCATION from{source, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
        D3D12_TEXTURE_COPY_LOCATION to{scratch.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
        cl->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
        transition(cl, scratch.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        transition(cl, destination, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_RENDER_TARGET);
        ID3D12DescriptorHeap *heaps[] = {srv.Get()};
        cl->SetDescriptorHeaps(1, heaps);
        cl->SetGraphicsRootSignature(root.Get());
        cl->SetPipelineState(pipeline.Get());
        cl->SetGraphicsRootDescriptorTable(0, srv->GetGPUDescriptorHandleForHeapStart());
        const bool linear = format == DXGI_FORMAT_R16G16B16A16_FLOAT || format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB ||
                            format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
        // The same 10-bit eye that xreyeblit decodes to SDR is still
        // display-referred PQ here. Use NVIDIA's HDR detection thresholds
        // before that conversion, without decoding or tone mapping twice.
        const auto mode = linear ? NISHDRMode::Linear :
            (format==DXGI_FORMAT_R10G10B10A2_UNORM ? NISHDRMode::PQ : NISHDRMode::None);
        const float strength = signedAmount / 500.0f;
        NISConfig config{};
        NVSharpenUpdateConfig(config, std::max(0.0f, strength), 0, 0, width, height, width, height,
                              0, 0, mode);
        static_assert(offsetof(NISConfig, kScaleX) == 12 * sizeof(float));
        cl->SetGraphicsRoot32BitConstants(1, 12, &config, 0);
        struct { UINT lastX, lastY, hdrMode; float signedStrength; } tail{width - 1, height - 1, static_cast<UINT>(mode), strength};
        cl->SetGraphicsRoot32BitConstants(1, 4, &tail, 12);
        cl->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
        D3D12_VIEWPORT viewport{0, 0, (float)width, (float)height, 0, 1};
        D3D12_RECT scissor{0, 0, (LONG)width, (LONG)height};
        cl->RSSetViewports(1, &viewport);
        cl->RSSetScissorRects(1, &scissor);
        cl->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        cl->DrawInstanced(3, 1, 0, 0);
        transition(cl, destination, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_DEST);
        transition(cl, scratch.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
        if (lastFence.Get() != fence) lastFence = fence;
        lastUse = signal;
    }
};
} // namespace dlss_sharpness
