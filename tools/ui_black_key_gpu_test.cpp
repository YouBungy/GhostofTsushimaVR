#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cassert>
#include <cmath>
#include <cstring>
#include <initializer_list>
using u32=unsigned int; using u64=unsigned long long;
static constexpr unsigned GV_UITEX=3;
static ID3D12Device *dev=nullptr;
static void logf(const char*,...){}
#include "../mod/src/xrkey.h"
#define OK(x) assert(SUCCEEDED(x))
int main(){
 OK(D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&dev)));
 ID3D12CommandQueue *q=nullptr;D3D12_COMMAND_QUEUE_DESC qd{};OK(dev->CreateCommandQueue(&qd,IID_PPV_ARGS(&q)));
 ID3D12CommandAllocator *a=nullptr;OK(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&a)));
 ID3D12GraphicsCommandList *c=nullptr;OK(dev->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,a,nullptr,IID_PPV_ARGS(&c)));
 ID3D12Fence *f=nullptr;OK(dev->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&f)));HANDLE ev=CreateEventW(nullptr,FALSE,FALSE,nullptr);
 auto resource=[&](D3D12_RESOURCE_DESC d,D3D12_HEAP_TYPE type,D3D12_RESOURCE_STATES st){D3D12_HEAP_PROPERTIES hp{};hp.Type=type;ID3D12Resource*r=nullptr;OK(dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,st,nullptr,IID_PPV_ARGS(&r)));return r;};
 const UINT n=64;D3D12_RESOURCE_DESC td{};td.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;td.Width=td.Height=n;td.DepthOrArraySize=td.MipLevels=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;
 auto src=resource(td,D3D12_HEAP_TYPE_DEFAULT,D3D12_RESOURCE_STATE_COPY_DEST);td.Flags=D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;auto dst=resource(td,D3D12_HEAP_TYPE_DEFAULT,D3D12_RESOURCE_STATE_COPY_SOURCE);
 D3D12_RESOURCE_DESC bd{};bd.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;bd.Width=n*n*4;bd.Height=bd.DepthOrArraySize=bd.MipLevels=1;bd.SampleDesc.Count=1;bd.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
 auto up=resource(bd,D3D12_HEAP_TYPE_UPLOAD,D3D12_RESOURCE_STATE_GENERIC_READ),rb=resource(bd,D3D12_HEAP_TYPE_READBACK,D3D12_RESOURCE_STATE_COPY_DEST);
 unsigned char *p;OK(up->Map(0,nullptr,(void**)&p));for(UINT y=0;y<n;y++)for(UINT x=0;x<n;x++){auto i=(y*n+x)*4;p[i]=p[i+1]=p[i+2]=(x<n/2?0:255);p[i+3]=255;}up->Unmap(0,nullptr);
 D3D12_TEXTURE_COPY_LOCATION upload{up,D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT,{}};upload.PlacedFootprint.Footprint={DXGI_FORMAT_R8G8B8A8_UNORM,n,n,1,256};D3D12_TEXTURE_COPY_LOCATION input{src,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,{}};c->CopyTextureRegion(&input,0,0,0,&upload,nullptr);

 auto bar=[&](ID3D12Resource*r,D3D12_RESOURCE_STATES a,D3D12_RESOURCE_STATES b){D3D12_RESOURCE_BARRIER v{};v.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;v.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,a,b};c->ResourceBarrier(1,&v);};
 bar(src,D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
 ID3D12DescriptorHeap *rtv=nullptr;D3D12_DESCRIPTOR_HEAP_DESC hd{};hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;hd.NumDescriptors=1;OK(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&rtv)));
 auto handle=rtv->GetCPUDescriptorHandleForHeapStart();dev->CreateRenderTargetView(dst,nullptr,handle);
 ID3D12Resource* sources[GV_UITEX]={src,src,src};
 UINT64 serial=0;
 for(bool full : {false,true}) {
  bar(dst,D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET);
  assert(key::draw(c,sources,0,1,handle,n,n,DXGI_FORMAT_R8G8B8A8_UNORM,false,full));
  bar(dst,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_SOURCE);
  auto out=upload;out.pResource=rb;D3D12_TEXTURE_COPY_LOCATION target{dst,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,{}};c->CopyTextureRegion(&out,0,0,0,&target,nullptr);
  OK(c->Close());ID3D12CommandList *lists[]={c};q->ExecuteCommandLists(1,lists);OK(q->Signal(f,++serial));OK(f->SetEventOnCompletion(serial,ev));assert(WaitForSingleObject(ev,10000)==WAIT_OBJECT_0);
  OK(rb->Map(0,nullptr,(void**)&p));
  for(UINT y=0;y<n;y++)for(UINT x=0;x<n;x++){auto i=(y*n+x)*4;assert(p[i+3]==(x<n/2&&!full?0:255));assert(p[i]==(x<n/2?0:255));}
  rb->Unmap(0,nullptr);OK(a->Reset());OK(c->Reset(a,nullptr));
 }
 puts("PASS actual UI shader: HUD black keys out; cinematic black and white remain opaque");
 // Production uses an sRGB RTV. Check individual texels, fine glyph-like
 // strokes and midtones: black/white alone cannot catch double gamma or blur.
 unsigned char expected[n*n*4];
 for(UINT y=0;y<n;y++)for(UINT x=0;x<n;x++){
  auto i=(y*n+x)*4;
  unsigned char v=(x==17 || y==31)?255:((x+y)&1?224:96);
  expected[i]=expected[i+1]=expected[i+2]=v;expected[i+3]=255;
 }
 OK(up->Map(0,nullptr,(void**)&p));memcpy(p,expected,sizeof expected);up->Unmap(0,nullptr);
 bar(src,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_COPY_DEST);
 c->CopyTextureRegion(&input,0,0,0,&upload,nullptr);
 bar(src,D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
 D3D12_RENDER_TARGET_VIEW_DESC srgb{};srgb.Format=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;srgb.ViewDimension=D3D12_RTV_DIMENSION_TEXTURE2D;
 dev->CreateRenderTargetView(dst,&srgb,handle);
 for(bool full : {false,true}) {
  bar(dst,D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET);
  assert(key::draw(c,sources,0,1,handle,n,n,srgb.Format,false,full));
  bar(dst,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_SOURCE);
  auto out=upload;out.pResource=rb;D3D12_TEXTURE_COPY_LOCATION target{dst,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,{}};c->CopyTextureRegion(&out,0,0,0,&target,nullptr);
  OK(c->Close());ID3D12CommandList *lists[]={c};q->ExecuteCommandLists(1,lists);OK(q->Signal(f,++serial));OK(f->SetEventOnCompletion(serial,ev));assert(WaitForSingleObject(ev,10000)==WAIT_OBJECT_0);
  OK(rb->Map(0,nullptr,(void**)&p));
  for(UINT i=0;i<sizeof expected;i++)assert(abs((int)p[i]-(int)expected[i])<=1);
  rb->Unmap(0,nullptr);OK(a->Reset());OK(c->Reset(a,nullptr));
 }
 puts("PASS actual UI shader: sRGB midtones, one-pixel strokes and checkerboard preserved in HUD and cinematic paths");
 return 0;
}
