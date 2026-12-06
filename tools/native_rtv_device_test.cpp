// Run with no arguments for repaired-subresource readback, then --unfixed-control
// in a separate process for the original invalid RTV on a disposable WARP device.
#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#ifndef NATIVE_RTV_CONTROL_ONLY
#include "../mod/src/native_rtv_create.h"
#endif

using Microsoft::WRL::ComPtr;

static void require(bool condition, const char* operation) {
    if (!condition) { std::fprintf(stderr, "FAIL %s\n", operation); std::exit(1); }
}
static void check(HRESULT result, const char* operation) {
    if (FAILED(result)) { std::fprintf(stderr, "FAIL %s HRESULT=%08lx\n", operation, (unsigned long)result); std::exit(1); }
}
#define HR(expr) check((expr), #expr)

static ComPtr<ID3D12Resource> resource(ID3D12Device* device, const D3D12_RESOURCE_DESC& desc,
                                      D3D12_HEAP_TYPE type, D3D12_RESOURCE_STATES state) {
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = type;
    heap.CreationNodeMask = heap.VisibleNodeMask = 1;
    ComPtr<ID3D12Resource> result;
    HR(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&result)));
    return result;
}

static ComPtr<ID3D12DescriptorHeap> descriptorHeap(ID3D12Device* device, UINT count) {
    D3D12_DESCRIPTOR_HEAP_DESC desc{};
    desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    desc.NumDescriptors = count;
    ComPtr<ID3D12DescriptorHeap> heap;
    HR(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&heap)));
    return heap;
}

static D3D12_RESOURCE_DESC texture(DXGI_FORMAT format, UINT layers) {
    D3D12_RESOURCE_DESC d{};
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    d.Width = d.Height = 8;
    d.DepthOrArraySize = static_cast<UINT16>(layers);
    d.MipLevels = 2;
    d.Format = format;
    d.SampleDesc.Count = 1;
    d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    return d;
}

static D3D12_RENDER_TARGET_VIEW_DESC makeView(DXGI_FORMAT format, UINT layers, UINT mip, UINT slice) {
    D3D12_RENDER_TARGET_VIEW_DESC d{};
    d.Format = format;
    if (layers == 1) {
        d.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        d.Texture2D.MipSlice = mip;
    } else {
        d.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
        d.Texture2DArray.MipSlice = mip;
        d.Texture2DArray.FirstArraySlice = slice;
        d.Texture2DArray.ArraySize = 1;
    }
    return d;
}

static void unfixedControl(ID3D12Device* dev) {
    auto tex = resource(dev, texture(DXGI_FORMAT_R16G16B16A16_FLOAT, 1), D3D12_HEAP_TYPE_DEFAULT,
                        D3D12_RESOURCE_STATE_RENDER_TARGET);
    auto heap = descriptorHeap(dev, 1);
    auto view = makeView(DXGI_FORMAT_R8G8B8A8_UNORM, 1, 0, 0);
    HR(dev->GetDeviceRemovedReason());
    dev->CreateRenderTargetView(tex.Get(), &view, heap->GetCPUDescriptorHandleForHeapStart());
    const HRESULT reason = dev->GetDeviceRemovedReason();
    std::printf("unfixed RGBA8 view on FP16: device removal reason 0x%08lx\n", (unsigned long)reason);
    require(reason == DXGI_ERROR_INVALID_CALL, "original view must produce the reported INVALID_CALL");
}

#ifndef NATIVE_RTV_CONTROL_ONLY
static void checkPresentationKey() {
    using namespace native_rtv;
    for (size_t offset : {size_t(0x6f0), size_t(0xd20)}) {
        require(presentationKeyCandidate(0, offset, 0xb1a00a, 28), "startup display view");
        require(!presentationKeyCandidate(1, offset, 0xb1a00a, 28), "leave MRT slots alone");
        require(!presentationKeyCandidate(0, offset, 0xb1a80a, 28), "leave sRGB view alone");
        require(!presentationKeyCandidate(0, offset, 0xb1a00a, 24), "already correct");
    }
    require(!presentationKeyCandidate(0, 0x798, 0xb1a00a, 28), "other scheduler attachment");
    unsigned char key = 28, dirty = 0;
    auto d = texture(DXGI_FORMAT_R10G10B10A2_UNORM, 1);
    d.Flags = D3D12_RESOURCE_FLAG_NONE;
    require(!alignPresentationKey(key, dirty, d) && key == 28 && dirty == 0, "no RT flag");
    d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    d.SampleDesc.Count = 2;
    require(!alignPresentationKey(key, dirty, d) && key == 28 && dirty == 0, "multisampling");
    d.SampleDesc.Count = 1;
    require(alignPresentationKey(key, dirty, d) && key == 24 && dirty == 1, "reselect ten-bit PSO");
    dirty = 0;
    require(!alignPresentationKey(key, dirty, d) && key == 24 && !dirty, "no redundant dirtiness");
}

static void checkTypedCastCapabilities() {
    struct Capability {
        HRESULT result;
        BOOL supported;
        HRESULT CheckFeatureSupport(D3D12_FEATURE feature, void* data, UINT size) const {
            require(feature == D3D12_FEATURE_D3D12_OPTIONS3 &&
                    size == sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS3), "typed cast capability queried");
            static_cast<D3D12_FEATURE_DATA_D3D12_OPTIONS3*>(data)->CastingFullyTypedFormatSupported = supported;
            return result;
        }
    };
    for (auto format : {DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, DXGI_FORMAT_R8G8B8A8_UINT,
                        DXGI_FORMAT_R8G8B8A8_SINT}) {
        const DXGI_FORMAT original = DXGI_FORMAT_R8G8B8A8_UNORM;
        for (const Capability caps : {Capability{S_OK, TRUE}, Capability{S_OK, FALSE}, Capability{E_INVALIDARG, FALSE}}) {
            const auto expected = SUCCEEDED(caps.result) && caps.supported ? original : format;
            require(native_rtv::formatForDevice(&caps, original, format) == expected, "typed casting capability fallback");
        }
    }
    std::puts("PASS original views retained only with confirmed device typed-cast support");
}

struct DrawPipeline {
    ComPtr<ID3D12RootSignature> root;
    ComPtr<ID3DBlob> vs, ps;

    explicit DrawPipeline(ID3D12Device* dev) {
        const char shader[] =
            "float4 vs(uint id:SV_VertexID):SV_Position{float2 v=float2((id<<1)&2,id&2);return float4(v.x*2-1,1-v.y*2,0,1);}"
            "float4 ps():SV_Target{return float4(0,1,0,1);}";
        HR(D3DCompile(shader, sizeof shader-1, nullptr, nullptr, nullptr, "vs", "vs_5_0", 0, 0, &vs, nullptr));
        HR(D3DCompile(shader, sizeof shader-1, nullptr, nullptr, nullptr, "ps", "ps_5_0", 0, 0, &ps, nullptr));
        D3D12_ROOT_SIGNATURE_DESC desc{}; ComPtr<ID3DBlob> encoded;
        HR(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &encoded, nullptr));
        HR(dev->CreateRootSignature(0, encoded->GetBufferPointer(), encoded->GetBufferSize(), IID_PPV_ARGS(&root)));
    }

    ComPtr<ID3D12PipelineState> create(ID3D12Device* dev, DXGI_FORMAT format) const {
        D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};
        desc.pRootSignature = root.Get();
        desc.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
        desc.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
        auto& blend = desc.BlendState.RenderTarget[0];
        blend.SrcBlend = blend.SrcBlendAlpha = D3D12_BLEND_ONE;
        blend.DestBlend = blend.DestBlendAlpha = D3D12_BLEND_ZERO;
        blend.BlendOp = blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        blend.LogicOp = D3D12_LOGIC_OP_NOOP;
        blend.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        desc.RasterizerState.DepthClipEnable = TRUE;
        desc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
        desc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
        desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        desc.NumRenderTargets = 1; desc.RTVFormats[0] = format;
        desc.SampleDesc.Count = 1; desc.SampleMask = ~0u;
        ComPtr<ID3D12PipelineState> pso;
        HR(dev->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pso)));
        return pso;
    }
};

static void checkTexture(ID3D12Device* dev, ID3D12CommandQueue* queue, DXGI_FORMAT backing,
                         DXGI_FORMAT expectedView, UINT layers, DXGI_FORMAT requested=DXGI_FORMAT_R8G8B8A8_UNORM) {
    const auto desc = texture(backing, layers);
    auto tex = resource(dev, desc, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    const UINT count = desc.MipLevels * layers;
    auto heap = descriptorHeap(dev, count + 1);
    const UINT stride = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    const auto slot = [&](UINT i) {
        auto h = heap->GetCPUDescriptorHandleForHeapStart(); h.ptr += SIZE_T(i) * stride; return h;
    };
    ComPtr<ID3D12CommandAllocator> allocator;
    HR(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)));
    ComPtr<ID3D12GraphicsCommandList> list;
    HR(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), nullptr, IID_PPV_ARGS(&list)));
    const float zero[4] = {};
    for (UINT i = 0; i < count; ++i) {
        auto knownGood = makeView(expectedView, layers, i % desc.MipLevels, i / desc.MipLevels);
        dev->CreateRenderTargetView(tex.Get(), &knownGood, slot(i));
        list->ClearRenderTargetView(slot(i), zero, 0, nullptr);
    }

    // Same subresource selection as the game, including nonzero mip/array indices.
    const auto view = makeView(requested, layers, 1, layers - 1);
    bool corrected = false;
    native_rtv::create(dev, tex.Get(), &view, slot(count),
        [&](const D3D12_RESOURCE_DESC& actual, const D3D12_RENDER_TARGET_VIEW_DESC& original, DXGI_FORMAT replacement) {
            require(!corrected && actual.Format == backing && replacement == expectedView, "wrong RTV correction");
            require(original.Format == requested, "original RTV was overwritten");
            corrected = true;
        });
    require(corrected == (requested != expectedView), "unexpected correction count");
    HR(dev->GetDeviceRemovedReason());
    const float color[4] = {1, 0, 0, 1};
    list->ClearRenderTargetView(slot(count), color, 0, nullptr);
    static const DrawPipeline draw(dev);
    unsigned char key = static_cast<unsigned char>(requested), dirty = 0;
    const bool changed = native_rtv::alignPresentationKey(key, dirty, tex->GetDesc());
    const bool display = layers == 1 && (backing == DXGI_FORMAT_R10G10B10A2_UNORM ||
                                        backing == DXGI_FORMAT_R16G16B16A16_FLOAT);
    require(changed == display && dirty == unsigned(display), "presentation pipeline scope");
    require(display ? key == expectedView : key == requested, "presentation pipeline format");
    const auto pso = draw.create(dev, display ? DXGI_FORMAT(key) : expectedView);
    const auto target = slot(count);
    list->SetPipelineState(pso.Get()); list->SetGraphicsRootSignature(draw.root.Get());
    list->OMSetRenderTargets(1, &target, FALSE, nullptr);
    const D3D12_VIEWPORT viewport{0,0,4,4,0,1};
    const D3D12_RECT leftHalf{0,0,2,4};
    list->RSSetViewports(1,&viewport); list->RSSetScissorRects(1,&leftHalf);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3,1,0,0);

    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition = {tex.Get(), D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                          D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE};
    list->ResourceBarrier(1, &barrier);
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT regions[4]{};
    UINT64 bytes = 0;
    dev->GetCopyableFootprints(&desc, 0, count, 0, regions, nullptr, nullptr, &bytes);
    D3D12_RESOURCE_DESC buffer{};
    buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; buffer.Width = bytes; buffer.Height = 1;
    buffer.DepthOrArraySize = buffer.MipLevels = 1; buffer.SampleDesc.Count = 1;
    buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    auto readback = resource(dev, buffer, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST);
    for (UINT i = 0; i < count; ++i) {
        D3D12_TEXTURE_COPY_LOCATION src{}, dst{};
        src.pResource = tex.Get(); src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; src.SubresourceIndex = i;
        dst.pResource = readback.Get(); dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; dst.PlacedFootprint = regions[i];
        list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    }
    HR(list->Close());
    ID3D12CommandList* commands[] = {list.Get()}; queue->ExecuteCommandLists(1, commands);
    ComPtr<ID3D12Fence> fence;
    HR(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
    HR(queue->Signal(fence.Get(), 1));
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr); require(event != nullptr, "CreateEvent");
    HR(fence->SetEventOnCompletion(1, event));
    require(WaitForSingleObject(event, 10000) == WAIT_OBJECT_0, "readback fence timeout");
    CloseHandle(event);
    HR(dev->GetDeviceRemovedReason());

    uint64_t red = 0xff0000ffu, green = 0xff00ff00u;
    UINT pixelBytes = 4;
    if (expectedView == DXGI_FORMAT_R10G10B10A2_UNORM) { red = 0xc00003ffu; green = 0xc00ffC00u; }
    if (expectedView == DXGI_FORMAT_B8G8R8A8_UNORM) red = 0xffff0000u;
    if (expectedView == DXGI_FORMAT_R16G16B16A16_FLOAT) {
        red = UINT64_C(0x3c00000000003c00); green = UINT64_C(0x3c0000003c000000); pixelBytes = 8;
    }
    void* data = nullptr;
    D3D12_RANGE read{0, static_cast<SIZE_T>(bytes)}; HR(readback->Map(0, &read, &data));
    for (UINT i = 0; i < count; ++i) {
        const auto& r = regions[i];
        for (UINT y = 0; y < r.Footprint.Height; ++y) for (UINT x = 0; x < r.Footprint.Width; ++x) {
            const auto* pixel = static_cast<const uint8_t*>(data) + r.Offset + y*r.Footprint.RowPitch + x*pixelBytes;
            const uint64_t expected = i != count-1 ? 0 : x < 2 ? green : red;
            require(std::memcmp(pixel, &expected, pixelBytes) == 0, "unexpected pixel after GPU clear and draw");
        }
    }
    D3D12_RANGE written{0,0}; readback->Unmap(0, &written);
    std::printf("PASS backing=%u view=%u layers=%u tested all pixels in %u subresources\n",
                unsigned(backing), unsigned(expectedView), layers, count);
}
#endif

int main(int argc, char** argv) {
    ComPtr<IDXGIFactory4> factory; ComPtr<IDXGIAdapter1> adapter; ComPtr<ID3D12Device> dev;
    HR(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
    const bool hardware = argc == 2 && std::strcmp(argv[1], "--hardware") == 0;
    if (hardware) {
        for (UINT i = 0; factory->EnumAdapters1(i, adapter.ReleaseAndGetAddressOf()) == S_OK; ++i) {
            DXGI_ADAPTER_DESC1 info{}; HR(adapter->GetDesc1(&info));
            if (!(info.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) &&
                SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev)))) break;
        }
        require(dev.Get() != nullptr, "hardware D3D12 adapter unavailable");
    } else {
        HR(factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter)));
        HR(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev)));
    }
    DXGI_ADAPTER_DESC1 info{}; HR(adapter->GetDesc1(&info)); std::printf("adapter %ls\n", info.Description);
    if (argc == 2 && std::strcmp(argv[1], "--unfixed-control") == 0) { unfixedControl(dev.Get()); return 0; }
#ifdef NATIVE_RTV_CONTROL_ONLY
    return 2;
#else
    require(argc == 1 || hardware, "unexpected arguments");
    checkPresentationKey();
    checkTypedCastCapabilities();
    D3D12_COMMAND_QUEUE_DESC desc{};
    ComPtr<ID3D12CommandQueue> queue; HR(dev->CreateCommandQueue(&desc, IID_PPV_ARGS(&queue)));
    for (UINT layers : {1u, 2u}) {
        checkTexture(dev.Get(), queue.Get(), DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM, layers);
        checkTexture(dev.Get(), queue.Get(), DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, layers);
        checkTexture(dev.Get(), queue.Get(), DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, layers,
                     DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
        checkTexture(dev.Get(), queue.Get(), DXGI_FORMAT_R10G10B10A2_UNORM, DXGI_FORMAT_R10G10B10A2_UNORM, layers);
        checkTexture(dev.Get(), queue.Get(), DXGI_FORMAT_R16G16B16A16_FLOAT, DXGI_FORMAT_R16G16B16A16_FLOAT, layers);
        checkTexture(dev.Get(), queue.Get(), DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_B8G8R8A8_UNORM, layers);
    }
    return 0;
#endif
}
