#pragma once
#include "first_steps_models.inc"
#include "first_steps_driver_geometry.h"
#include "first_steps_controller_parts.h"
#include "first_steps_props.h"
#include "first_steps_shader_cache.inc"
#include "first_steps_controller_asset.h"

namespace first_steps_gpu {
static unsigned eyeWidth=0,eyeHeight=0;
static UINT samples=1;
static u64 lastDrawAt=0,lastDrawFence=0;
struct Card { ID3D12DescriptorHeap* texture=nullptr; XrPosef pose{}; XrExtent2Df size{}; };
static void sceneSize(){
    const auto w=std::max(vcv[0].recommendedImageRectWidth,vcv[1].recommendedImageRectWidth);
    const auto h=std::max(vcv[0].recommendedImageRectHeight,vcv[1].recommendedImageRectHeight);
    const UINT rw=w?w:1024,rh=h?h:1024;
    const float fit=std::min({1.f,float(g_roomMaxWidth/2)/rw,float(g_roomMaxHeight)/rh});
    eyeWidth=std::max(1u,unsigned(rw*fit));eyeHeight=std::max(1u,unsigned(rh*fit));
}
static Chain eyes;
static ID3D12DescriptorHeap *dsv=nullptr;
static ID3D12Resource *depth=nullptr,*geometry=nullptr,*propGeometry=nullptr;
static ID3D12RootSignature *root=nullptr;
static ID3D12PipelineState *pso=nullptr,*cardPso=nullptr;
static ID3D12Resource *multisampledColor=nullptr;
static ID3D12DescriptorHeap *multisampledRtv=nullptr;
static void stopControllerArt();
static bool tried=false,ready=false;

template<class T> static void drop(T*& p){if(p){p->Release();p=nullptr;}}
static void clearDeviceModels();
static void stop(){stopControllerArt();clearDeviceModels();drop(cardPso);drop(multisampledColor);drop(multisampledRtv);killChain(eyes);drop(dsv);drop(depth);drop(geometry);drop(propGeometry);drop(root);drop(pso);ready=false;}
static bool upload(ID3D12Resource **out,unsigned long long size){
    D3D12_HEAP_PROPERTIES h{};h.Type=D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=size;d.Height=1;
    d.DepthOrArraySize=d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    return SUCCEEDED(dev->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(out)));
}
#include "first_steps_controller_gpu.inc"
static bool start(){
    if(tried)return ready;tried=true;
    auto build=[](){
        sceneSize();
        if(!makeChain(eyes,2*eyeWidth,eyeHeight,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB))return false;
        auto supportsTwo=[](DXGI_FORMAT fmt){
            D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS q{fmt,2,D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE,0};
            return SUCCEEDED(dev->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS,&q,sizeof q))&&q.NumQualityLevels;
        };
        if(uint64_t(eyeWidth)*2*eyeHeight*16<=192ull*1024*1024&&supportsTwo(eyes.fmt)&&supportsTwo(DXGI_FORMAT_D32_FLOAT)){
            auto desc=eyes.img[0]->GetDesc();desc.Format=eyes.fmt;desc.SampleDesc.Count=2;desc.SampleDesc.Quality=0;
            desc.Flags=D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
            D3D12_HEAP_PROPERTIES h{};h.Type=D3D12_HEAP_TYPE_DEFAULT;
            D3D12_CLEAR_VALUE clear{};clear.Format=eyes.fmt;clear.Color[3]=1;
            D3D12_DESCRIPTOR_HEAP_DESC dh{};dh.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;dh.NumDescriptors=1;
            if(SUCCEEDED(dev->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&desc,D3D12_RESOURCE_STATE_RENDER_TARGET,&clear,IID_PPV_ARGS(&multisampledColor)))&&
               SUCCEEDED(dev->CreateDescriptorHeap(&dh,IID_PPV_ARGS(&multisampledRtv)))){
                dev->CreateRenderTargetView(multisampledColor,nullptr,multisampledRtv->GetCPUDescriptorHandleForHeapStart());samples=2;
            }else{drop(multisampledColor);drop(multisampledRtv);}
        }
        D3D12_ROOT_PARAMETER par[2]{};par[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;par[0].Constants.Num32BitValues=36;
        D3D12_DESCRIPTOR_RANGE textures{};textures.RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;textures.NumDescriptors=1;
        par[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;par[1].DescriptorTable={1,&textures};par[1].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_STATIC_SAMPLER_DESC sampler{};sampler.Filter=D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;sampler.MaxLOD=D3D12_FLOAT32_MAX;
        sampler.ComparisonFunc=D3D12_COMPARISON_FUNC_ALWAYS;sampler.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC rs{};rs.NumParameters=2;rs.pParameters=par;rs.NumStaticSamplers=1;rs.pStaticSamplers=&sampler;rs.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
        ID3DBlob* signature=nullptr;
        if(FAILED(D3D12SerializeRootSignature(&rs,D3D_ROOT_SIGNATURE_VERSION_1,&signature,nullptr)))return false;
        const HRESULT rh=dev->CreateRootSignature(0,signature->GetBufferPointer(),signature->GetBufferSize(),IID_PPV_ARGS(&root));signature->Release();
        if(FAILED(rh))return false;
        D3D12_INPUT_ELEMENT_DESC ie{"POSITION",0,DXGI_FORMAT_R8G8B8A8_SINT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0};
        D3D12_GRAPHICS_PIPELINE_STATE_DESC ps{};ps.pRootSignature=root;ps.VS={first_steps_shaders::vs,sizeof first_steps_shaders::vs};
        ps.PS={first_steps_shaders::ps,sizeof first_steps_shaders::ps};ps.InputLayout={&ie,1};
        ps.SampleMask=UINT_MAX;ps.SampleDesc.Count=samples;ps.RasterizerState.MultisampleEnable=samples>1;ps.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;
        ps.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;ps.RasterizerState.DepthClipEnable=TRUE;
        ps.BlendState.RenderTarget[0].RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;ps.NumRenderTargets=1;ps.RTVFormats[0]=eyes.fmt;
        ps.DSVFormat=DXGI_FORMAT_D32_FLOAT;ps.DepthStencilState.DepthEnable=TRUE;ps.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ALL;
        ps.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_LESS;ps.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        if(FAILED(dev->CreateGraphicsPipelineState(&ps,IID_PPV_ARGS(&pso))))return false;
        ps.InputLayout={};ps.VS={first_steps_shaders::vsCard,sizeof first_steps_shaders::vsCard};
        ps.PS={first_steps_shaders::psCard,sizeof first_steps_shaders::psCard};
        if(FAILED(dev->CreateGraphicsPipelineState(&ps,IID_PPV_ARGS(&cardPso))))return false;
        D3D12_DESCRIPTOR_HEAP_DESC hd{};hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_DSV;hd.NumDescriptors=1;
        if(FAILED(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&dsv))))return false;
        D3D12_RESOURCE_DESC z{};z.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;z.Width=2*eyeWidth;z.Height=eyeHeight;
        z.DepthOrArraySize=z.MipLevels=1;z.SampleDesc.Count=samples;z.Flags=D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;z.Format=DXGI_FORMAT_D32_FLOAT;
        D3D12_CLEAR_VALUE clear{};clear.Format=z.Format;clear.DepthStencil.Depth=1;
        D3D12_HEAP_PROPERTIES heap{};heap.Type=D3D12_HEAP_TYPE_DEFAULT;
        if(FAILED(dev->CreateCommittedResource(&heap,D3D12_HEAP_FLAG_NONE,&z,D3D12_RESOURCE_STATE_DEPTH_WRITE,&clear,IID_PPV_ARGS(&depth))))return false;
        dev->CreateDepthStencilView(depth,nullptr,dsv->GetCPUDescriptorHandleForHeapStart());
        using namespace first_steps_models;
        const auto& last=ranges[sizeof(ranges)/sizeof(ranges[0])-1][1];size_t bytes=last.offset+4*last.vertices+2*last.indices;
        if(!upload(&geometry,bytes))return false;
        unsigned char* data=nullptr;D3D12_RANGE read{0,0};
        if(FAILED(geometry->Map(0,&read,(void**)&data)))return false;
        unsigned acc=0,bits=0;size_t out=0;
        for(auto s:chunks)for(;*s&&*s!='=';s++){
            const unsigned v=*s=='+'?62:*s=='/'?63:*s>='a'?*s-'a'+26:*s>='A'?*s-'A':*s-'0'+52;
            acc=(acc<<6)|v;bits+=6;if(bits>=8){bits-=8;if(out<bytes)data[out++]=(unsigned char)(acc>>bits);}
        }
        geometry->Unmap(0,nullptr);if(out!=bytes)return false;
        static const first_steps_props::Geometry props;
        const UINT propBytes=props.count*sizeof(first_steps_props::Vertex);
        if(!upload(&propGeometry,propBytes))return false;
        void *mapped=nullptr;if(FAILED(propGeometry->Map(0,&read,&mapped)))return false;
        memcpy(mapped,props.vertices.data(),propBytes);propGeometry->Unmap(0,nullptr);return true;
    };
    ready=build();if(!ready){stop();logf("VR practice: controller renderer unavailable; title input remains available");}
    return ready;
}
#include "first_steps_driver_gpu.inc"
static int model(int h) {
    static_assert(sizeof(first_steps_models::ranges)/sizeof(first_steps_models::ranges[0]) == first_steps_controller_model::Count, "tutorial controller range table");
    return first_steps_controller_model::choose(S->inProfile[h], xin::promptController[h],
                                                vrprompt::profileFamily(h), xin::promptSystem);
}
static void drawProps(ID3D12GraphicsCommandList *c,const XrView &eye,const first_steps_props::Scene &scene){
    using namespace first_steps;
    using namespace first_steps_host;
    static const first_steps_props::Geometry shapes;
    if(!scene.count)return;
    D3D12_VERTEX_BUFFER_VIEW vb{propGeometry->GetGPUVirtualAddress(),UINT(shapes.count*sizeof(first_steps_props::Vertex)),sizeof(first_steps_props::Vertex)};
    c->IASetVertexBuffers(0,1,&vb);
    const auto &head=rawHead.position;
    float values[9][4]{};
    memcpy(values[0],&bodyOrientation,16);
    memcpy(values[2],&eye.pose.orientation,16);memcpy(values[3],&eye.pose.position,12);
    values[4][0]=tanf(eye.fov.angleLeft);values[4][1]=tanf(eye.fov.angleRight);
    values[4][2]=tanf(eye.fov.angleUp);values[4][3]=tanf(eye.fov.angleDown);
    for(unsigned i=0;i<scene.count;i++){
        const auto &p=scene.items[i];const auto offset=rotate(bodyOrientation,p.a);
        values[1][0]=head.x+offset.x;values[1][1]=head.y+offset.y;values[1][2]=head.z+offset.z;
        const auto along=subtract(p.b,p.a),dir=unit(along);
        const auto up=unit(cross(dir,p.side),unit(cross(dir,std::fabs(dir.y)<.9f?Point{0,1,0}:Point{0,0,1})));
        const auto right=mul(unit(cross(up,dir)),p.width/90.f),vertical=mul(up,p.depth/90.f),forward=mul(along,.01f);
        memcpy(values[6],&right,12);memcpy(values[7],&vertical,12);memcpy(values[8],&forward,12);
        values[5][2]=float(p.material);
        c->SetGraphicsRoot32BitConstants(0,36,values,0);
        const auto &range=shapes.range[unsigned(p.mesh)];c->DrawInstanced(range.count,1,range.first,0);
    }
}
static bool releaseIfIdle(u64 now){
    if(!ready||!lastDrawAt||now<lastDrawAt||now-lastDrawAt<2000)return false;
    if(ownFence&&ownFence->GetCompletedValue()<lastDrawFence)return false;
    // A model can still be decoding when the player exits. Polling here avoids
    // bringing a file read or a GPU fence wait into normal gameplay.
    for(const auto& e:controller_art_gpu::entries)if(e.task&&WaitForSingleObject(e.task,0)!=WAIT_OBJECT_0)return false;
    for(const auto& pair:deviceGeometry)for(const auto& e:pair)if(e.task&&WaitForSingleObject(e.task,0)!=WAIT_OBJECT_0)return false;
    stop();tried=false;samples=1;lastDrawAt=lastDrawFence=0;return true;
}
struct Frame {bool acquired=false,drawn=false;u32 index=0;XrCompositionLayerProjectionView view[2]{};};
static Frame record(ID3D12GraphicsCommandList*c,const XrView (&views)[2],bool eligible,const int (&parts)[2],Card card={}){
    Frame f{};
    if(!eligible){if(ready)releaseIfIdle(GetTickCount64());return f;}
    if(!start()||eyes.broken||!acquire(eyes,f.index))return f;
    DeviceGeometry *hands[2]{};
    for(int h=0;h<2;++h)if(first_steps_host::tracked[h].poseValid&1u)hands[h]=deviceModel(h);
    f.acquired=true;
    prepareControllerArt(c,pso,eyes.fmt);
    const auto dh=dsv->GetCPUDescriptorHandleForHeapStart();auto rt=eyes.rtv->GetCPUDescriptorHandleForHeapStart();rt.ptr+=eyes.step*f.index;
    if(multisampledRtv)rt=multisampledRtv->GetCPUDescriptorHandleForHeapStart();
    float black[4]={0,0,0,1};c->ClearRenderTargetView(rt,black,0,nullptr);c->ClearDepthStencilView(dh,D3D12_CLEAR_FLAG_DEPTH,1.f,0,0,nullptr);
    c->OMSetRenderTargets(1,&rt,FALSE,&dh);c->SetGraphicsRootSignature(root);c->SetPipelineState(pso);c->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    const auto props=first_steps_props::build(first_steps_host::room,first_steps_host::posed,first_steps_host::room.last);
    for(int e=0;e<2;e++){
        D3D12_RECT sc{LONG(e*eyeWidth),0,LONG((e+1)*eyeWidth),LONG(eyeHeight)};D3D12_VIEWPORT vp{float(e*eyeWidth),0,float(eyeWidth),float(eyeHeight),0,1};
        c->RSSetScissorRects(1,&sc);c->RSSetViewports(1,&vp);
        const auto& eye=views[e];auto& view=f.view[e];view={XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW};view.pose=eye.pose;view.fov=eye.fov;
        view.subImage.swapchain=eyes.sc;view.subImage.imageRect={{int(e*eyeWidth),0},{int(eyeWidth),int(eyeHeight)}};
        if(card.texture){
            float uniforms[9][4]{};memcpy(uniforms[0],&card.pose.orientation,16);memcpy(uniforms[1],&card.pose.position,12);
            memcpy(uniforms[2],&eye.pose.orientation,16);memcpy(uniforms[3],&eye.pose.position,12);
            uniforms[4][0]=tanf(eye.fov.angleLeft);uniforms[4][1]=tanf(eye.fov.angleRight);
            uniforms[4][2]=tanf(eye.fov.angleUp);uniforms[4][3]=tanf(eye.fov.angleDown);
            uniforms[5][0]=card.size.width;uniforms[5][1]=card.size.height;
            c->SetPipelineState(cardPso);c->SetDescriptorHeaps(1,&card.texture);
            c->SetGraphicsRootDescriptorTable(1,card.texture->GetGPUDescriptorHandleForHeapStart());
            c->SetGraphicsRoot32BitConstants(0,36,uniforms,0);c->DrawInstanced(6,1,0,0);c->SetPipelineState(pso);
        }
        for(int h=0;h<2;h++){auto hand=first_steps_host::tracked[h];if(!(hand.poseValid&1u))continue;
            const auto& room=first_steps_host::room;
            if(!h&&room.lesson==first_steps::Lesson::Flame&&room.gear.flameOnRail){
                const auto localPoint=first_steps::rotate(first_steps_host::bodyOrientation,room.gear.flamePoint);
                const auto centre=first_steps_host::rawHead.position;
                hand.grip.p[0]=centre.x+localPoint.x;hand.grip.p[1]=centre.y+localPoint.y;hand.grip.p[2]=centre.z+localPoint.z;
            }
            const auto* device=hands[h];
            const auto& range=device?device->range:first_steps_models::ranges[model(h)][h];
            const auto gpu=(device?device->buffer:geometry)->GetGPUVirtualAddress()+range.offset;
            D3D12_VERTEX_BUFFER_VIEW vbuf{gpu,range.vertices*4,4};D3D12_INDEX_BUFFER_VIEW ibuf{gpu+range.vertices*4,range.indices*2,DXGI_FORMAT_R16_UINT};
            c->IASetVertexBuffers(0,1,&vbuf);c->IASetIndexBuffer(&ibuf);
            float values[9][4]{};memcpy(values[0],hand.grip.q,16);memcpy(values[1],hand.grip.p,12);
            memcpy(values[2],&eye.pose.orientation,16);memcpy(values[3],&eye.pose.position,12);
            values[4][0]=tanf(eye.fov.angleLeft);values[4][1]=tanf(eye.fov.angleRight);values[4][2]=tanf(eye.fov.angleUp);values[4][3]=tanf(eye.fov.angleDown);
            const auto mask=first_steps_controller_parts::pressed(h,hand,first_steps_host::secondaryMask(h,hand));
            values[5][0]=float(parts[h]);values[5][1]=float(mask);
            if(!device&&drawControllerArt(c,model(h),h,values)){c->SetGraphicsRootSignature(root);c->SetPipelineState(pso);continue;}
            c->SetGraphicsRoot32BitConstants(0,36,values,0);c->DrawIndexedInstanced(range.indices,1,0,0,0);
        }
        drawProps(c,eye,props);
    }
    if(multisampledColor){
        auto* dst=eyes.img[f.index];D3D12_RESOURCE_BARRIER transitions[2]={
            barrier(multisampledColor,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_RESOLVE_SOURCE),
            barrier(dst,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_RESOLVE_DEST)};
        c->ResourceBarrier(2,transitions);c->ResolveSubresource(dst,0,multisampledColor,0,eyes.fmt);
        for(auto& t:transitions)std::swap(t.Transition.StateBefore,t.Transition.StateAfter);
        c->ResourceBarrier(2,transitions);
    }
    lastDrawAt=GetTickCount64();lastDrawFence=ownNext;f.drawn=true;return f;
}
}

