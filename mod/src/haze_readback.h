#pragma once
// A readback owns its destination until the caller's submission fence retires.
// No timing/frame-count heuristic is a substitute for that fence.
namespace haze_readback {
struct Image {
    ID3D12Resource *buffer=nullptr;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
    UINT rows=0; UINT64 rowBytes=0, bytes=0;
    bool prepare(ID3D12Resource *source, UINT64 limit) {
        if(buffer||!source)return false;
        const auto d=source->GetDesc();
        if((d.Dimension!=D3D12_RESOURCE_DIMENSION_TEXTURE2D&&d.Dimension!=D3D12_RESOURCE_DIMENSION_TEXTURE3D)||
           d.SampleDesc.Count!=1||d.MipLevels<1||(d.Flags&D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL))return false;
        ID3D12Device *device=nullptr;
        if(FAILED(source->GetDevice(IID_PPV_ARGS(&device)))||!device)return false;
        device->GetCopyableFootprints(&d,0,1,0,&footprint,&rows,&rowBytes,&bytes);
        bool ok=bytes&&bytes<=limit&&bytes!=UINT64_MAX;
        if(ok){
            D3D12_HEAP_PROPERTIES heap{};heap.Type=D3D12_HEAP_TYPE_READBACK;
            D3D12_RESOURCE_DESC b{};b.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;b.Width=bytes;
            b.Height=1;b.DepthOrArraySize=1;b.MipLevels=1;b.SampleDesc.Count=1;b.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            ok=SUCCEEDED(device->CreateCommittedResource(&heap,D3D12_HEAP_FLAG_NONE,&b,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&buffer)));
        }
        device->Release();return ok;
    }
    void record(ID3D12GraphicsCommandList *list,ID3D12Resource *source) {
        D3D12_TEXTURE_COPY_LOCATION from{},to{};
        from.pResource=source;from.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        to.pResource=buffer;to.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;to.PlacedFootprint=footprint;
        list->CopyTextureRegion(&to,0,0,0,&from,nullptr);
    }
    bool write(const wchar_t *path) {
        if(!buffer)return false;
        void *p=nullptr;D3D12_RANGE range{0,SIZE_T(bytes)};
        if(FAILED(buffer->Map(0,&range,&p))||!p)return false;
        FILE *f=_wfopen(path,L"wb");bool ok=false;
        if(f){ok=fwrite(p,1,size_t(bytes),f)==size_t(bytes);ok=(fclose(f)==0)&&ok;}
        D3D12_RANGE none{0,0};buffer->Unmap(0,&none);return ok;
    }
    void release(){if(buffer)buffer->Release();*this=Image{};}
};
inline bool retired(ID3D12Fence *fence,UINT64 value) {
    if(!fence||!value)return false;
    const UINT64 done=fence->GetCompletedValue();
    return done!=UINT64_MAX&&done>=value;
}
}
