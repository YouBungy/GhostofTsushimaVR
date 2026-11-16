#include "../mod/src/shadow_history_copy.h"
#include <d3d12sdklayers.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using Microsoft::WRL::ComPtr;
static void check(HRESULT h){if(FAILED(h)){std::printf("HRESULT %08lx\n",(unsigned long)h);std::exit(1);}}
int main(){
 ComPtr<ID3D12Debug> debug;bool validation=SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)));if(validation)debug->EnableDebugLayer();
 ComPtr<ID3D12Device> dev;check(D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&dev)));
 ComPtr<ID3D12InfoQueue> info;dev.As(&info);
 D3D12_COMMAND_QUEUE_DESC qd{};ComPtr<ID3D12CommandQueue> q;check(dev->CreateCommandQueue(&qd,IID_PPV_ARGS(&q)));
 D3D12_RESOURCE_DESC td{};td.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;td.Width=4;td.Height=4;td.DepthOrArraySize=1;td.MipLevels=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;
 D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};UINT64 bytes;dev->GetCopyableFootprints(&td,0,1,0,&footprint,nullptr,nullptr,&bytes);const UINT64 span=(bytes+511)&~511ull;
 auto texture=[&](bool bank,D3D12_RESOURCE_STATES initial){ComPtr<ID3D12Resource> r;D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_DEFAULT;auto d=td;if(bank)d.Flags=D3D12_RESOURCE_FLAG_ALLOW_SIMULTANEOUS_ACCESS;check(dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,initial,nullptr,IID_PPV_ARGS(&r)));return r;};
 auto buffer=[&](D3D12_HEAP_TYPE type,D3D12_RESOURCE_STATES state){ComPtr<ID3D12Resource> r;D3D12_HEAP_PROPERTIES hp{};hp.Type=type;D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=span*2;d.Height=d.DepthOrArraySize=d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;check(dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,state,nullptr,IID_PPV_ARGS(&r)));return r;};
 auto upload=buffer(D3D12_HEAP_TYPE_UPLOAD,D3D12_RESOURCE_STATE_GENERIC_READ),readback=buffer(D3D12_HEAP_TYPE_READBACK,D3D12_RESOURCE_STATE_COPY_DEST);
 unsigned char* data;check(upload->Map(0,nullptr,(void**)&data));memset(data,0x55,span);memset(data+span,0xaa,span);upload->Unmap(0,nullptr);
 ComPtr<ID3D12Resource> source[2],bank[2],target[2];ComPtr<ID3D12CommandAllocator> allocator[2];ComPtr<ID3D12GraphicsCommandList> list[2];
 for(int i=0;i<2;i++){source[i]=texture(false,D3D12_RESOURCE_STATE_COPY_DEST);bank[i]=texture(true,D3D12_RESOURCE_STATE_COMMON);target[i]=texture(false,D3D12_RESOURCE_STATE_COPY_DEST);check(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&allocator[i])));check(dev->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,allocator[i].Get(),nullptr,IID_PPV_ARGS(&list[i])));}
 for(int i=0;i<2;i++){D3D12_TEXTURE_COPY_LOCATION from{},to{};from.pResource=upload.Get();from.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;from.PlacedFootprint=footprint;from.PlacedFootprint.Offset=span*i;to.pResource=source[i].Get();to.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;list[0]->CopyTextureRegion(&to,0,0,0,&from,nullptr);shadow_history::transition(list[0].Get(),source[i].Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_COPY_SOURCE);}
 for(int i=0;i<2;i++){
  auto l=list[i].Get();shadow_history::save(l,bank[0].Get(),source[i].Get());shadow_history::save(l,bank[1].Get(),source[1-i].Get());shadow_history::restore(l,target[i].Get(),bank[0].Get());
  shadow_history::transition(l,target[i].Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_COPY_SOURCE);
  D3D12_TEXTURE_COPY_LOCATION from{},to{};from.pResource=target[i].Get();from.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;to.pResource=readback.Get();to.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;to.PlacedFootprint=footprint;to.PlacedFootprint.Offset=span*i;l->CopyTextureRegion(&to,0,0,0,&from,nullptr);check(l->Close());
 }
 ID3D12CommandList* lists[]={list[0].Get(),list[1].Get()};q->ExecuteCommandLists(2,lists);
 ComPtr<ID3D12Fence> fence;check(dev->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)));check(q->Signal(fence.Get(),1));HANDLE event=CreateEvent(nullptr,FALSE,FALSE,nullptr);check(fence->SetEventOnCompletion(1,event));if(WaitForSingleObject(event,10000)!=WAIT_OBJECT_0)return 2;CloseHandle(event);
 check(readback->Map(0,nullptr,(void**)&data));bool ok=true;for(int i=0;i<2;i++)for(int y=0;y<4;y++)for(int x=0;x<16;x++)ok&=data[span*i+y*footprint.Footprint.RowPitch+x]==(i?0xaa:0x55);readback->Unmap(0,nullptr);
 if(info)for(UINT64 i=0;i<info->GetNumStoredMessages();i++){SIZE_T size=0;info->GetMessage(i,nullptr,&size);auto m=(D3D12_MESSAGE*)malloc(size);info->GetMessage(i,m,&size);if(m->Severity<=D3D12_MESSAGE_SEVERITY_ERROR){ok=false;puts(m->pDescription);}free(m);}
 printf("Shadow bank GPU: two lists in one submission, write/read/overwrite/read %s; debug layer %s\n",ok?"PASS":"FAIL",validation?"on":"unavailable");return ok?0:1;
}
