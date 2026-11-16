#pragma once
// Desktop-only crop, recorded AFTER the original eye has been captured for XR.
namespace desktop_mirror {
static ID3D12RootSignature *root=nullptr;static ID3D12PipelineState *pso=nullptr;
static ID3D12DescriptorHeap *srv=nullptr,*rtv=nullptr;static DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;
static const char shader[]=R"(
Texture2D<float4> image:register(t0);SamplerState smp:register(s0);
cbuffer C:register(b0){float crop;};
struct V{float4 p:SV_Position;float2 uv:TEXCOORD0;};
V vs(uint id:SV_VertexID){V v;float2 u=float2((id<<1)&2,id&2);v.p=float4(u*float2(2,-2)+float2(-1,1),0,1);v.uv=float2(u.x,.5+(u.y-.5)*crop);return v;}
float4 ps(V v):SV_Target{return image.SampleLevel(smp,v.uv,0);}
)";
static bool init(ID3D12Device *dev,DXGI_FORMAT fmt){
 if(pso)return fmt==format;
 // A failed optional mirror must not recompile shaders on every game frame.
 static bool attempted=false;if(attempted)return false;attempted=true;
 auto dc=LoadLibraryW(L"d3dcompiler_47.dll");
 struct Library { HMODULE h; ~Library(){if(h)FreeLibrary(h);} } library{dc};
 using Compile=HRESULT(WINAPI*)(LPCVOID,SIZE_T,LPCSTR,const D3D_SHADER_MACRO*,ID3DInclude*,LPCSTR,LPCSTR,UINT,UINT,ID3DBlob**,ID3DBlob**);
 using Serialize=HRESULT(WINAPI*)(const D3D12_ROOT_SIGNATURE_DESC*,D3D_ROOT_SIGNATURE_VERSION,ID3DBlob**,ID3DBlob**);
 auto compile=dc?(Compile)(void*)GetProcAddress(dc,"D3DCompile"):nullptr;
 auto serialize=(Serialize)(void*)GetProcAddress(GetModuleHandleW(L"d3d12.dll"),"D3D12SerializeRootSignature");
 if(!compile||!serialize)return false;
 ID3DBlob *vs=nullptr,*ps=nullptr,*rb=nullptr;
 if(FAILED(compile(shader,sizeof(shader)-1,"desktop mirror",nullptr,nullptr,"vs","vs_5_0",0,0,&vs,nullptr)))return false;
 if(FAILED(compile(shader,sizeof(shader)-1,"desktop mirror",nullptr,nullptr,"ps","ps_5_0",0,0,&ps,nullptr))){vs->Release();return false;}
 D3D12_DESCRIPTOR_RANGE range{};range.RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;range.NumDescriptors=1;
 D3D12_ROOT_PARAMETER param[2]{};param[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;param[0].DescriptorTable={1,&range};param[0].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
 param[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;param[1].Constants={0,0,1};param[1].ShaderVisibility=D3D12_SHADER_VISIBILITY_VERTEX;
 D3D12_STATIC_SAMPLER_DESC sm{};sm.Filter=D3D12_FILTER_MIN_MAG_MIP_LINEAR;sm.AddressU=sm.AddressV=sm.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;sm.MaxLOD=D3D12_FLOAT32_MAX;sm.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
 D3D12_ROOT_SIGNATURE_DESC desc{2,param,1,&sm,D3D12_ROOT_SIGNATURE_FLAG_NONE};
 bool ok=SUCCEEDED(serialize(&desc,D3D_ROOT_SIGNATURE_VERSION_1,&rb,nullptr));
 if(ok)ok=SUCCEEDED(dev->CreateRootSignature(0,rb->GetBufferPointer(),rb->GetBufferSize(),IID_PPV_ARGS(&root)));
 if(rb)rb->Release();
 D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};d.pRootSignature=root;d.VS={vs->GetBufferPointer(),vs->GetBufferSize()};d.PS={ps->GetBufferPointer(),ps->GetBufferSize()};d.SampleMask=~0u;d.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;d.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;d.RasterizerState.DepthClipEnable=TRUE;d.BlendState.RenderTarget[0].RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;d.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;d.NumRenderTargets=1;d.RTVFormats[0]=fmt;d.SampleDesc.Count=1;
 if(ok)ok=SUCCEEDED(dev->CreateGraphicsPipelineState(&d,IID_PPV_ARGS(&pso)));vs->Release();ps->Release();
 D3D12_DESCRIPTOR_HEAP_DESC hd{};hd.NumDescriptors=3;hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;hd.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
 if(ok)ok=SUCCEEDED(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&srv)));hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;hd.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
 if(ok)ok=SUCCEEDED(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&rtv)));
 if(!ok){if(pso){pso->Release();pso=nullptr;}if(root){root->Release();root=nullptr;}if(srv){srv->Release();srv=nullptr;}if(rtv){rtv->Release();rtv=nullptr;}return false;}
 format=fmt;return true;
}
static bool draw(ID3D12Device *dev,ID3D12GraphicsCommandList *cl,ID3D12Resource *src,ID3D12Resource *dst,int ring,float crop,float windowAspect,D3D12_RESOURCE_STATES srcBefore){
 const auto d=dst->GetDesc();if(!init(dev,d.Format))return false;
 auto sh=srv->GetCPUDescriptorHandleForHeapStart();auto gh=srv->GetGPUDescriptorHandleForHeapStart();const auto stride=dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);sh.ptr+=ring*stride;gh.ptr+=ring*stride;
 D3D12_SHADER_RESOURCE_VIEW_DESC sd{};sd.Format=d.Format;sd.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;sd.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;sd.Texture2D.MipLevels=1;dev->CreateShaderResourceView(src,&sd,sh);
 auto rh=rtv->GetCPUDescriptorHandleForHeapStart();rh.ptr+=ring*dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);dev->CreateRenderTargetView(dst,nullptr,rh);
 auto bar=[&](ID3D12Resource *r,D3D12_RESOURCE_STATES a,D3D12_RESOURCE_STATES b){D3D12_RESOURCE_BARRIER v{};v.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;v.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,a,b};cl->ResourceBarrier(1,&v);};
 bar(src,srcBefore,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);bar(dst,D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET);
 const float black[4]={0,0,0,1};cl->ClearRenderTargetView(rh,black,0,nullptr);
 const float target=16.f/9.f,wa=windowAspect>.1f?windowAspect:target;float w=(float)d.Width,h=(float)d.Height;
 if(wa>target)w*=target/wa;else h*=wa/target;
 D3D12_VIEWPORT vp{((float)d.Width-w)*.5f,((float)d.Height-h)*.5f,w,h,0,1};D3D12_RECT rect{0,0,(LONG)d.Width,(LONG)d.Height};
 cl->SetDescriptorHeaps(1,&srv);cl->SetGraphicsRootSignature(root);cl->SetPipelineState(pso);cl->SetGraphicsRootDescriptorTable(0,gh);cl->SetGraphicsRoot32BitConstants(1,1,&crop,0);cl->OMSetRenderTargets(1,&rh,FALSE,nullptr);cl->RSSetViewports(1,&vp);cl->RSSetScissorRects(1,&rect);cl->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);cl->DrawInstanced(3,1,0,0);
 bar(src,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_COMMON);bar(dst,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PRESENT);return true;
}
}
