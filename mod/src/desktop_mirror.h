#pragma once
#include "spectator_bytecode.h"
#include "spectator_view.h"
// The game's original eye has already been captured before this desktop-only draw.
namespace desktop_mirror {
// DXGI permits at most sixteen queued frames. These replay descriptors are
// separate from the game's three live capture descriptors.
static constexpr unsigned replaySlots=16;
static thread_local spectator::WindowArea windowArea{};
static ID3D12RootSignature *root=nullptr;static ID3D12PipelineState *pso=nullptr;
static ID3D12DescriptorHeap *srv=nullptr,*rtv=nullptr;
static bool init(ID3D12Device *dev,DXGI_FORMAT fmt,bool stereo=false){
 static ID3D12PipelineState* programs[256]{};static bool attempted[256]{};
 if(unsigned(fmt)>=128)return false;const unsigned key=unsigned(fmt)+(stereo?128:0);
 if(programs[key]){pso=programs[key];return true;}if(attempted[key])return false;attempted[key]=true;
 if(!root){
  using Serialize=HRESULT(WINAPI*)(const D3D12_ROOT_SIGNATURE_DESC*,D3D_ROOT_SIGNATURE_VERSION,ID3DBlob**,ID3DBlob**);
  auto serialize=(Serialize)(void*)GetProcAddress(GetModuleHandleW(L"d3d12.dll"),"D3D12SerializeRootSignature");
  if(!serialize)return false;
  D3D12_DESCRIPTOR_RANGE range{D3D12_DESCRIPTOR_RANGE_TYPE_SRV,2,5,0,0};
  D3D12_ROOT_PARAMETER param[3]{};param[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;param[0].DescriptorTable={1,&range};param[0].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
  param[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;param[1].Constants={1,0,1};param[1].ShaderVisibility=D3D12_SHADER_VISIBILITY_VERTEX;
  D3D12_STATIC_SAMPLER_DESC sm{};sm.Filter=D3D12_FILTER_MIN_MAG_MIP_LINEAR;sm.AddressU=sm.AddressV=sm.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;sm.MaxLOD=D3D12_FLOAT32_MAX;sm.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
  param[2].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;param[2].Constants={0,0,sizeof(spectator::SceneCB)/4};param[2].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
  D3D12_ROOT_SIGNATURE_DESC desc{3,param,1,&sm,D3D12_ROOT_SIGNATURE_FLAG_NONE};ID3DBlob *rb=nullptr;
  if(FAILED(serialize(&desc,D3D_ROOT_SIGNATURE_VERSION_1,&rb,nullptr)))return false;
  const auto hr=dev->CreateRootSignature(0,rb->GetBufferPointer(),rb->GetBufferSize(),IID_PPV_ARGS(&root));rb->Release();if(FAILED(hr))return false;
 }
 D3D12_DESCRIPTOR_HEAP_DESC hd{};hd.NumDescriptors=2*(3+replaySlots);hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;hd.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
 if(!srv&&FAILED(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&srv))))return false;hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;hd.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
 if(!rtv&&FAILED(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&rtv))))return false;
 D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};d.pRootSignature=root;d.VS={::spectator::shader::blitVS,sizeof ::spectator::shader::blitVS};d.PS={::spectator::shader::blitPS,sizeof ::spectator::shader::blitPS};
 if(stereo)d.PS={spectator::shader::desktopWidePS,sizeof spectator::shader::desktopWidePS};
 d.SampleMask=~0u;d.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;d.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;d.RasterizerState.DepthClipEnable=TRUE;d.BlendState.RenderTarget[0].RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;d.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;d.NumRenderTargets=1;d.RTVFormats[0]=fmt;d.SampleDesc.Count=1;
 if(FAILED(dev->CreateGraphicsPipelineState(&d,IID_PPV_ARGS(&programs[key]))))return false;pso=programs[key];return true;
}
static bool draw(ID3D12Device *dev,ID3D12GraphicsCommandList *cl,ID3D12Resource *src,ID3D12Resource *dst,int ring,float crop,float windowAspect,D3D12_RESOURCE_STATES srcBefore,ID3D12Resource* other=nullptr,const spectator::SceneCB* scene=nullptr,D3D12_RESOURCE_STATES otherBefore=D3D12_RESOURCE_STATE_COMMON){
 const auto d=dst->GetDesc();if(!init(dev,d.Format,scene!=nullptr))return false;
 auto sh=srv->GetCPUDescriptorHandleForHeapStart();auto gh=srv->GetGPUDescriptorHandleForHeapStart();const auto stride=dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);sh.ptr+=2*ring*stride;gh.ptr+=2*ring*stride;
 D3D12_SHADER_RESOURCE_VIEW_DESC sd{};sd.Format=d.Format;sd.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;sd.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;sd.Texture2D.MipLevels=1;dev->CreateShaderResourceView(src,&sd,sh);sh.ptr+=stride;dev->CreateShaderResourceView(other,&sd,sh);
 auto rh=rtv->GetCPUDescriptorHandleForHeapStart();rh.ptr+=ring*dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);dev->CreateRenderTargetView(dst,nullptr,rh);
 auto bar=[&](ID3D12Resource *r,D3D12_RESOURCE_STATES a,D3D12_RESOURCE_STATES b){D3D12_RESOURCE_BARRIER v{};v.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;v.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,a,b};cl->ResourceBarrier(1,&v);};
 bar(src,srcBefore,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);if(other&&other!=src)bar(other,otherBefore,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);bar(dst,D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET);
 const float black[4]={0,0,0,1};cl->ClearRenderTargetView(rh,black,0,nullptr);
 const float target=16.f/9.f,wa=windowAspect>.1f?windowAspect:target;float regionW=float(d.Width)*windowArea.w,regionH=float(d.Height)*windowArea.h,w=regionW,h=regionH;
 if(wa>target)w*=target/wa;else h*=wa/target;
 D3D12_VIEWPORT vp{float(d.Width)*windowArea.x+(regionW-w)*.5f,float(d.Height)*windowArea.y+(regionH-h)*.5f,w,h,0,1};D3D12_RECT rect{0,0,(LONG)d.Width,(LONG)d.Height};
 cl->SetDescriptorHeaps(1,&srv);cl->SetGraphicsRootSignature(root);cl->SetPipelineState(pso);cl->SetGraphicsRootDescriptorTable(0,gh);cl->SetGraphicsRoot32BitConstants(1,1,&crop,0);if(scene)cl->SetGraphicsRoot32BitConstants(2,sizeof(*scene)/4,scene,0);cl->OMSetRenderTargets(1,&rh,FALSE,nullptr);cl->RSSetViewports(1,&vp);cl->RSSetScissorRects(1,&rect);cl->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);cl->DrawInstanced(3,1,0,0);
 bar(src,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_COMMON);if(other&&other!=src)bar(other,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_COMMON);bar(dst,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PRESENT);return true;
}
}
