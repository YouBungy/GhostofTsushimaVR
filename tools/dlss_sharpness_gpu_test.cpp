#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <array>
#include <cassert>
#include <cstdio>
#include "../mod/src/dlss_sharpness.h"

using Microsoft::WRL::ComPtr;
static void ok(HRESULT hr) {
    if (FAILED(hr)) { std::fprintf(stderr, "D3D12 failure 0x%08lx\n", (unsigned long)hr); std::abort(); }
}
static void transition(ID3D12GraphicsCommandList *cl, ID3D12Resource *image,
                       D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
    D3D12_RESOURCE_BARRIER b{};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition = {image, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, from, to};
    cl->ResourceBarrier(1, &b);
}

static void run(DXGI_FORMAT format) {
    constexpr UINT n = 64;
    const bool pq = format == DXGI_FORMAT_R10G10B10A2_UNORM;
    using Image = std::array<unsigned char, n * n * 4>;
    ComPtr<ID3D12Device> dev;
    ok(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev)));
    ComPtr<ID3D12CommandQueue> queue;
    D3D12_COMMAND_QUEUE_DESC qd{};
    ok(dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue)));
    ComPtr<ID3D12CommandAllocator> allocator;
    ok(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)));
    ComPtr<ID3D12GraphicsCommandList> cl;
    ok(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), nullptr, IID_PPV_ARGS(&cl)));
    ComPtr<ID3D12Fence> fence;
    ok(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    assert(event);
    auto resource = [&](D3D12_RESOURCE_DESC d, D3D12_HEAP_TYPE type, D3D12_RESOURCE_STATES state) {
        D3D12_HEAP_PROPERTIES hp{}; hp.Type = type;
        ComPtr<ID3D12Resource> image;
        ok(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, state, nullptr, IID_PPV_ARGS(&image)));
        return image;
    };
    D3D12_RESOURCE_DESC image{};
    image.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    image.Width = image.Height = n;
    image.DepthOrArraySize = image.MipLevels = image.SampleDesc.Count = 1;
    image.Format = format;
    auto source = resource(image, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COPY_DEST);
    image.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    auto dest = resource(image, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COMMON);
    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; hd.NumDescriptors = 1;
    ComPtr<ID3D12DescriptorHeap> rtv;
    ok(dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&rtv)));
    auto target = rtv->GetCPUDescriptorHandleForHeapStart();
    dev->CreateRenderTargetView(dest.Get(), nullptr, target);
    D3D12_RESOURCE_DESC buffer{};
    buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    buffer.Width = sizeof(Image);
    buffer.Height = buffer.DepthOrArraySize = buffer.MipLevels = buffer.SampleDesc.Count = 1;
    buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    auto upload = resource(buffer, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
    auto readback = resource(buffer, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION from{upload.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
    from.PlacedFootprint.Footprint = {format, n, n, 1, 256};
    auto to = from; to.pResource = readback.Get();
    D3D12_TEXTURE_COPY_LOCATION in{source.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
    D3D12_TEXTURE_COPY_LOCATION out{dest.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
    dlss_sharpness::Pass pass;
    assert(pass.prepare(dev.Get(), format, n, n) == S_OK);
    UINT64 serial = 0;
    auto execute = [&] {
        ok(cl->Close());
        ID3D12CommandList *lists[] = {cl.Get()};
        queue->ExecuteCommandLists(1, lists);
        ok(queue->Signal(fence.Get(), ++serial));
        ok(fence->SetEventOnCompletion(serial, event));
        assert(WaitForSingleObject(event, 10000) == WAIT_OBJECT_0);
        ok(allocator->Reset()); ok(cl->Reset(allocator.Get(), nullptr));
    };
    auto read = [&] {
        Image pixels{}; void *data;
        ok(readback->Map(0, nullptr, &data));
        std::memcpy(pixels.data(), data, pixels.size());
        readback->Unmap(0, nullptr); return pixels;
    };
    std::array<int, 6> firstEye{};
    auto packed = [](const Image& pixels,size_t i) {
        uint32_t q; std::memcpy(&q, pixels.data()+i, 4); return q;
    };
    auto red = [&](const Image& pixels,size_t i) {
        return pq ? int(packed(pixels,i)&1023) : int(pixels[i]);
    };
    // Sharp transition, wider transition, and low-contrast detail.
    const unsigned char ramps[][7] = {
        {45, 48, 64, 110, 168, 184, 188},
        {36, 45, 64, 110, 168, 190, 200},
        {47, 50, 55, 63, 74, 79, 82},
    };
    for (int imageIndex = 0; imageIndex != 6; ++imageIndex) {
        const int eye = imageIndex % 2, pattern = imageIndex / 2;
        Image expected{};
        const int edge = 27 + 7 * eye;
        const auto& steps = ramps[pattern];
        for (int y = 0; y < (int)n; ++y) for (int x = 0; x < (int)n; ++x) {
            const size_t i = (y * n + x) * 4;
            const int sample = std::clamp(x - edge + 2, 0, 6);
            expected[i] = expected[i+1] = expected[i+2] = steps[sample];
            expected[i+3] = static_cast<unsigned char>(x + y);
            if (pq) {
                uint32_t v=steps[sample]*4;
                uint32_t q=v|(v<<10)|(v<<20)|(uint32_t((x+y)&3)<<30);
                std::memcpy(expected.data()+i,&q,4);
            }
        }
        void *mapped;
        ok(upload->Map(0, nullptr, &mapped)); std::memcpy(mapped, expected.data(), expected.size());
        upload->Unmap(0, nullptr);
        if (imageIndex) transition(cl.Get(), source.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
        cl->CopyTextureRegion(&in, 0, 0, 0, &from, nullptr);
        transition(cl.Get(), source.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
        int k = 0, previousSlope = -1;
        for (int amount : {-500, -250, 0, 165, 250, 500}) {
            if (amount) {
                pass.record(cl.Get(), source.Get(), dest.Get(), target, amount, fence.Get(), serial + 1);
            } else {
                transition(cl.Get(), dest.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST);
                cl->CopyTextureRegion(&out, 0, 0, 0, &in, nullptr);
            }
            transition(cl.Get(), dest.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
            cl->CopyTextureRegion(&to, 0, 0, 0, &out, nullptr);
            transition(cl.Get(), dest.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COMMON);
            execute(); auto result = read();
            if (!amount) assert(result == expected);
            for (UINT i = 0; i < result.size(); i += 4) {
                if(pq) assert((packed(result,i)>>30)==(packed(expected,i)>>30));
                else assert(result[i+3] == expected[i+3]);
                if (i/4%n < 10 || i/4%n > 50) assert(packed(result,i)==packed(expected,i));
            }
            size_t center = (n/2*n + edge) * 4;
            int slope = red(result,center+8) - red(result,center);
            std::printf("eye %d, slider %.1f, edge contrast %d\n", eye, (amount+500)/10.f, slope);
            if (pq && pattern == 0 && amount > 0) {
                // Both endpoint contrast ratios are at the PQ anti-ringing cutoff.
                // Verify suppression even at maximum gain, to within 2 HDR codes.
                assert(slope >= previousSlope && slope >= 416 && slope <= 418);
            } else {
                assert(slope > previousSlope);
            }
            previousSlope = slope;
            if (eye) assert(slope == firstEye[k]); else firstEye[k] = slope;
            ++k;
        }
        cl->CopyTextureRegion(&to, 0, 0, 0, &in, nullptr); execute(); assert(read() == expected);
    }
    dlss_sharpness::PairAmount pair;
    assert(pair.choose(250,true,0,11,3) == 250 && pair.choose(-100,true,1,12,3) == 250);
    assert(pair.choose(500,true,1,15,4) == 0);
    assert(dlss_sharpness::nativeDlss(1,3) && dlss_sharpness::nativeDlss(0,4) && !dlss_sharpness::nativeDlss(2,3));
    assert(dlss_sharpness::activeAmount(500,100,101) == 500 && !dlss_sharpness::activeAmount(500,0,101));
    float neutral = .5f, high = .751f; uint32_t stored = 751, invalid = 1001;
    assert(!dlss_sharpness::nativeAmount(&invalid));
    assert(!dlss_sharpness::nativeAmount(&neutral) && dlss_sharpness::nativeAmount(&high) == 251 &&
           dlss_sharpness::nativeAmount(&stored) == 251);
    CloseHandle(event);
    std::puts("PASS native sharpness, both eye outputs and original source verified by GPU readback");
}


int main(){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    std::puts("SDR 8-bit");run(DXGI_FORMAT_R8G8B8A8_UNORM);
    std::puts("HDR10 PQ 10-bit");run(DXGI_FORMAT_R10G10B10A2_UNORM);
}
