#pragma once
#include "native_rtv_format.h"
#include <d3d12.h>

// The game constructs the view from a saved format before resolving the actual
// texture. Both the bind and clear call sites take the same native descriptor.
namespace native_rtv {
// The display builder writes the true swap-chain format to two fields, but
// derives a third (the view) from a settings flag sampled before GetBuffer.
// Repair only these exact native encodings, after all current owners agree.
inline bool alignDisplayView(unsigned &packed, unsigned displayFormat, unsigned recordFormat,
                             unsigned width, unsigned height, const D3D12_RESOURCE_DESC &desc) {
    if (displayFormat != unsigned(desc.Format) || recordFormat != displayFormat ||
        !width || !height || desc.Width != width || desc.Height != height ||
        desc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D ||
        !(desc.Flags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET) ||
        desc.DepthOrArraySize != 1 || desc.MipLevels != 1 || desc.SampleDesc.Count != 1)
        return false;
    constexpr unsigned rgba8 = 0x00b1a00a, rgb10 = 0x00b1a008;
    if (packed == rgba8 && desc.Format == DXGI_FORMAT_R10G10B10A2_UNORM) packed = rgb10;
    else if (packed == rgb10 && desc.Format == DXGI_FORMAT_R8G8B8A8_UNORM) packed = rgba8;
    else return false;
    return true;
}

// Ctx_BindColor populates the PSO key before Ctx_FlushRT constructs views.
// Limit this repair to the primary colour attachments in the scheduler's
// native presentation passes. Other slots and offscreen passes are unrelated.
inline bool presentationKeyCandidate(unsigned slot, size_t targetOffset, unsigned packedFormat,
                                     unsigned char key) {
    return slot == 0 && (targetOffset == 0x6f0 || targetOffset == 0xd20) &&
           (packedFormat & 0xfffu) == 0x00au && key == DXGI_FORMAT_R8G8B8A8_UNORM;
}

inline bool alignPresentationKey(unsigned char &key, unsigned char &dirty,
                                  const D3D12_RESOURCE_DESC &desc) {
    if (key != DXGI_FORMAT_R8G8B8A8_UNORM ||
        desc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D ||
        !(desc.Flags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET) ||
        desc.SampleDesc.Count != 1 || desc.DepthOrArraySize != 1 ||
        (desc.Format != DXGI_FORMAT_R10G10B10A2_UNORM && desc.Format != DXGI_FORMAT_R16G16B16A16_FLOAT))
        return false;
    key = static_cast<unsigned char>(compatibleFormat(DXGI_FORMAT_R8G8B8A8_UNORM, desc.Format));
    dirty = 1;
    return true;
}

template<class Device>
inline DXGI_FORMAT formatForDevice(Device *device, DXGI_FORMAT requested, DXGI_FORMAT backing) {
    if (requested == DXGI_FORMAT_R8G8B8A8_UNORM &&
        (backing == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || backing == DXGI_FORMAT_R8G8B8A8_UINT ||
         backing == DXGI_FORMAT_R8G8B8A8_SINT)) {
        D3D12_FEATURE_DATA_D3D12_OPTIONS3 options{};
        if (FAILED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS3, &options, sizeof(options))) ||
            !options.CastingFullyTypedFormatSupported) return backing;
    }
    return compatibleFormat(requested, backing);
}

template<class OnCorrection>
inline void create(ID3D12Device *device, ID3D12Resource *resource,
                   const D3D12_RENDER_TARGET_VIEW_DESC *requested, D3D12_CPU_DESCRIPTOR_HANDLE dst,
                   const OnCorrection &onCorrection) {
    D3D12_RENDER_TARGET_VIEW_DESC view;
    if (resource && requested && requested->Format == DXGI_FORMAT_R8G8B8A8_UNORM &&
        (requested->ViewDimension == D3D12_RTV_DIMENSION_TEXTURE2D ||
         requested->ViewDimension == D3D12_RTV_DIMENSION_TEXTURE2DARRAY)) {
        const D3D12_RESOURCE_DESC backing = resource->GetDesc();
        if (backing.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE2D &&
            (backing.Flags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET)) {
            const DXGI_FORMAT corrected = formatForDevice(device, requested->Format, backing.Format);
            if (corrected != requested->Format) {
                view = *requested;
                view.Format = corrected;
                onCorrection(backing, *requested, corrected);
                requested = &view;
            }
        }
    }
    device->CreateRenderTargetView(resource, requested, dst);
}
} // namespace native_rtv
