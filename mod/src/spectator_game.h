#pragma once
#include "spectator_exchange.h"
#include "spectator_bytecode.h"
#include <wrl/client.h>
namespace spectator_game {
using Microsoft::WRL::ComPtr;
static spectator::Connection connection;
struct OpenSlot {unsigned host=0,generation=0;ComPtr<ID3D12Resource> texture;};
static OpenSlot resources[spectator::slotCount];
static ComPtr<ID3D12Fence> readyFence;static DWORD fenceOwner=0;
struct Read {
    spectator::Slot* slot=nullptr;ID3D12Resource* texture=nullptr;
    Read()=default;Read(const Read&)=delete;Read& operator=(const Read&)=delete;
    void complete(uint64_t fence){if(slot){if(fence)InterlockedExchange64(&slot->readUntil,fence);InterlockedExchange(&slot->lock,0);slot=nullptr;}}
    void submitting(uint64_t fence){if(slot)InterlockedExchange64(&slot->readUntil,fence);}
    ~Read(){complete(0);}
};
static void choose(Read& out,ID3D12Device* dev,const spectator::Request& request,uint32_t frame,uint32_t mode,uint64_t cut){
    const DWORD game=GetCurrentProcessId();if(!connection.open(game,true))return;
    spectator::request(connection.view,request);
    const uint64_t now=GetTickCount64();uint64_t newest=0;
    for(unsigned i=0;i<spectator::slotCount;i++){
        auto& s=connection.view->slots[i];if(InterlockedCompareExchange(&s.lock,2,0)!=0)continue;
        const auto image=s.image;bool ok=image.bars.same(request.bars)&&image.mode==mode&&spectator::eligible(image,request.epoch,mode?UINT32_MAX:request.origin,frame,cut,now)&&image.ready>newest;
        if(ok&&fenceOwner!=image.owner){
            wchar_t path[96];spectator::name(path,game,image.owner,0,-1);ComPtr<ID3D12Fence> next;
            if(spectator::namedObject(dev,path,next.GetAddressOf())){readyFence=next;fenceOwner=image.owner;}else ok=false;
        }
        if(ok&&readyFence){const UINT64 done=readyFence->GetCompletedValue();ok=done!=UINT64_MAX&&done>=image.ready;}else ok=false;
        auto& open=resources[i];if(ok&&(open.host!=image.owner||open.generation!=image.generation)){
            wchar_t path[96];spectator::name(path,game,image.owner,image.generation,(int)i);ComPtr<ID3D12Resource> next;
            if(spectator::namedObject(dev,path,next.GetAddressOf())){open.host=image.owner;open.generation=image.generation;open.texture=next;}else ok=false;
        }
        const auto desc=ok&&open.texture?open.texture->GetDesc():D3D12_RESOURCE_DESC{};
        if(ok&&desc.Format==(DXGI_FORMAT)request.format&&desc.Width==request.w&&desc.Height==request.h){
            out.complete(0);out.slot=&s;out.texture=open.texture.Get();newest=image.ready;
        }else InterlockedExchange(&s.lock,0);
    }
}
}

