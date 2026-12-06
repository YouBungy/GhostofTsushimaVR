// Included inside first_steps_gpu. Controller art has its own textured pipeline.
// Decode off the presentation thread. Upload only the model currently identified for each hand.
#include "first_steps_controller_shaders.inc"
static int model(int);
namespace controller_art_gpu {
using Microsoft::WRL::ComPtr;
using first_steps_controller_art::Mesh;
constexpr unsigned count = sizeof(first_steps_controller_art::meshes)/sizeof(Mesh);
struct Entry {
    HANDLE task=nullptr;
    bool requested=false,decoded=false;
    const Mesh *mesh=nullptr;
    std::vector<uint8_t> vertices,paint;
    ComPtr<ID3D12Resource> geometry,texture,staging;
};
static Entry entries[count];
static ComPtr<ID3D12RootSignature> signature;
static ComPtr<ID3D12PipelineState> pipeline;
static ComPtr<ID3D12DescriptorHeap> descriptors;
static UINT descriptorStep=0;
static bool tried=false;

static DWORD WINAPI readArt(void *parameter) {
    Entry &entry=*static_cast<Entry*>(parameter);
    using namespace first_steps_controller_art;
    const auto &mesh=*entry.mesh;
    const auto &skin=skins[mesh.skin];
    entry.decoded=decode(mesh.data,entry.vertices) && decode(skin.data,entry.paint);
    return 0;
}
static bool start(DXGI_FORMAT target,UINT sampleCount) {
    if (tried) return pipeline!=nullptr;
    tried=true;
    D3D12_DESCRIPTOR_RANGE range{};
    range.RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;range.NumDescriptors=1;
    D3D12_ROOT_PARAMETER parameters[2]{};
    parameters[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    parameters[0].Constants.Num32BitValues=24;
    parameters[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parameters[1].DescriptorTable={1,&range};
    parameters[1].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_STATIC_SAMPLER_DESC sampler{};
    sampler.Filter=D3D12_FILTER_ANISOTROPIC;
    sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.MaxAnisotropy=8;sampler.ComparisonFunc=D3D12_COMPARISON_FUNC_ALWAYS;
    sampler.MaxLOD=D3D12_FLOAT32_MAX;sampler.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC desc{};
    desc.NumParameters=2;desc.pParameters=parameters;desc.NumStaticSamplers=1;desc.pStaticSamplers=&sampler;
    desc.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    ComPtr<ID3DBlob> binary;
    if(FAILED(D3D12SerializeRootSignature(&desc,D3D_ROOT_SIGNATURE_VERSION_1,binary.GetAddressOf(),nullptr)) ||
       FAILED(dev->CreateRootSignature(0,binary->GetBufferPointer(),binary->GetBufferSize(),IID_PPV_ARGS(signature.GetAddressOf()))))return false;
    const D3D12_INPUT_ELEMENT_DESC format[]={
        {"POSITION",0,DXGI_FORMAT_R16G16B16A16_SINT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R8G8B8A8_SNORM,0,8,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},
        {"TEXCOORD",0,DXGI_FORMAT_R16G16_FLOAT,0,12,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0}
    };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC ps{};
    ps.pRootSignature=signature.Get();ps.InputLayout={format,3};
    ps.VS={first_steps_controller_shaders::vs,sizeof(first_steps_controller_shaders::vs)};
    ps.PS={first_steps_controller_shaders::ps,sizeof(first_steps_controller_shaders::ps)};
    ps.SampleMask=UINT_MAX;ps.SampleDesc.Count=sampleCount;ps.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;
    ps.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;ps.RasterizerState.DepthClipEnable=TRUE;
    ps.RasterizerState.MultisampleEnable=sampleCount>1;
    ps.BlendState.RenderTarget[0].RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
    ps.NumRenderTargets=1;ps.RTVFormats[0]=target;ps.DSVFormat=DXGI_FORMAT_D32_FLOAT;
    ps.DepthStencilState.DepthEnable=TRUE;ps.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ALL;
    ps.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_LESS;ps.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    D3D12_DESCRIPTOR_HEAP_DESC heap{};heap.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heap.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;heap.NumDescriptors=count;
    if(FAILED(dev->CreateDescriptorHeap(&heap,IID_PPV_ARGS(descriptors.GetAddressOf())))||
       FAILED(dev->CreateGraphicsPipelineState(&ps,IID_PPV_ARGS(pipeline.GetAddressOf()))))return false;
    descriptorStep=dev->GetDescriptorHandleIncrementSize(heap.Type);
    return true;
}
static bool uploadArt(ID3D12GraphicsCommandList *list,Entry &entry,unsigned slot) {
    const auto &mesh=*entry.mesh;
    const auto &skin=first_steps_controller_art::skins[mesh.skin];
    if(entry.vertices.size()!=size_t(mesh.vertices)*16+size_t(mesh.indices)*2 || skin.levels>16)return false;
    ComPtr<ID3D12Resource> geo,tex,stage;
    if(!upload(geo.GetAddressOf(),entry.vertices.size()))return false;
    D3D12_RANGE noRead{0,0};uint8_t *mapped=nullptr;
    if(FAILED(geo->Map(0,&noRead,reinterpret_cast<void**>(&mapped))))return false;
    std::memcpy(mapped,entry.vertices.data(),entry.vertices.size());geo->Unmap(0,nullptr);
    D3D12_RESOURCE_DESC img{};img.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    img.Format=DXGI_FORMAT_BC1_UNORM_SRGB;img.Width=img.Height=skin.width;img.MipLevels=UINT16(skin.levels);
    img.DepthOrArraySize=1;img.SampleDesc.Count=1;
    D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_DEFAULT;
    if(FAILED(dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&img,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,
                                           IID_PPV_ARGS(tex.GetAddressOf()))))return false;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprints[16]{};
    UINT rows[16]{};UINT64 rowBytes[16]{},total=0;
    dev->GetCopyableFootprints(&img,0,skin.levels,0,footprints,rows,rowBytes,&total);
    size_t expected=0;
    for(unsigned i=0;i<skin.levels;++i)expected+=size_t(rows[i]*rowBytes[i]);
    if(expected!=entry.paint.size() || !upload(stage.GetAddressOf(),total))return false;
    if(FAILED(stage->Map(0,&noRead,reinterpret_cast<void**>(&mapped))))return false;
    size_t offset=0;
    for(unsigned i=0;i<skin.levels;++i){
        auto *dest=mapped+footprints[i].Offset;
        for(unsigned row=0;row<rows[i];++row){
            std::memcpy(dest+size_t(row)*footprints[i].Footprint.RowPitch,entry.paint.data()+offset,size_t(rowBytes[i]));
            offset+=size_t(rowBytes[i]);
        }
    }
    stage->Unmap(0,nullptr);
    D3D12_SHADER_RESOURCE_VIEW_DESC srv{};srv.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srv.Format=img.Format;srv.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;srv.Texture2D.MipLevels=skin.levels;
    auto view=descriptors->GetCPUDescriptorHandleForHeapStart();view.ptr+=size_t(slot)*descriptorStep;
    dev->CreateShaderResourceView(tex.Get(),&srv,view);
    for(unsigned i=0;i<skin.levels;++i){
        D3D12_TEXTURE_COPY_LOCATION to{};to.pResource=tex.Get();to.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;to.SubresourceIndex=i;
        D3D12_TEXTURE_COPY_LOCATION from{};from.pResource=stage.Get();from.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;from.PlacedFootprint=footprints[i];
        list->CopyTextureRegion(&to,0,0,0,&from,nullptr);
    }
    D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition={tex.Get(),D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE};
    list->ResourceBarrier(1,&b);
    entry.geometry=std::move(geo);entry.texture=std::move(tex);entry.staging=std::move(stage);
    return true;
}
}
static void stopControllerArt() {
    using namespace controller_art_gpu;
    for(auto &entry:entries){
        if(entry.task){WaitForSingleObject(entry.task,INFINITE);CloseHandle(entry.task);}
        entry=Entry{};
    }
    pipeline.Reset();signature.Reset();descriptors.Reset();controller_art_gpu::tried=false;
}
static void prepareControllerArt(ID3D12GraphicsCommandList *list,ID3D12PipelineState *,DXGI_FORMAT target) {
    using namespace controller_art_gpu;
    for(unsigned hand=0;hand<2;++hand){
        if(!(first_steps_host::tracked[hand].poseValid&1u))continue;
        const auto *mesh=first_steps_controller_art::find(model(hand),hand);
        if(!mesh||!controller_art_gpu::start(target,samples))continue;
        const unsigned slot=static_cast<unsigned>(mesh-first_steps_controller_art::meshes);
        auto &entry=entries[slot];
        if(!entry.requested){
            entry.requested=true;entry.mesh=mesh;entry.task=CreateThread(nullptr,0,readArt,&entry,0,nullptr);
        }
        if(entry.task && WaitForSingleObject(entry.task,0)==WAIT_OBJECT_0){
            CloseHandle(entry.task);entry.task=nullptr;
            const bool ready=entry.decoded && uploadArt(list,entry,slot);
            std::vector<uint8_t>().swap(entry.vertices);std::vector<uint8_t>().swap(entry.paint);
            logf("VR practice: %s model %u, %u original triangles, texture %u, %s",
                 hand?"right":"left",mesh->model,mesh->indices/3,
                 first_steps_controller_art::skins[mesh->skin].width,ready?"ready":"unavailable");
        }
    }
}
static bool drawControllerArt(ID3D12GraphicsCommandList *list,int modelIndex,unsigned hand,const float values[][4]) {
    using namespace controller_art_gpu;
    const auto *mesh=first_steps_controller_art::find(modelIndex,hand);
    if(!mesh)return false;
    const unsigned slot=static_cast<unsigned>(mesh-first_steps_controller_art::meshes);
    const auto &entry=entries[slot];
    if(!entry.geometry)return false;
    const auto address=entry.geometry->GetGPUVirtualAddress();
    D3D12_VERTEX_BUFFER_VIEW vb{address,mesh->vertices*16,16};
    D3D12_INDEX_BUFFER_VIEW ib{address+vb.SizeInBytes,mesh->indices*2,DXGI_FORMAT_R16_UINT};
    ID3D12DescriptorHeap *heaps[]={descriptors.Get()};list->SetDescriptorHeaps(1,heaps);
    auto view=descriptors->GetGPUDescriptorHandleForHeapStart();view.ptr+=size_t(slot)*descriptorStep;
    list->SetPipelineState(pipeline.Get());list->SetGraphicsRootSignature(signature.Get());
    list->SetGraphicsRoot32BitConstants(0,24,values,0);list->SetGraphicsRootDescriptorTable(1,view);
    list->IASetVertexBuffers(0,1,&vb);list->IASetIndexBuffer(&ib);list->DrawIndexedInstanced(mesh->indices,1,0,0,0);
    return true;
}
