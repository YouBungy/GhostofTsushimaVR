#pragma once
#include <d3d12.h>
namespace shadow_history {
inline void transition(ID3D12GraphicsCommandList* list,ID3D12Resource* resource,D3D12_RESOURCE_STATES before,D3D12_RESOURCE_STATES after) {
    D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition={resource,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,before,after};list->ResourceBarrier(1,&b);
}
// Engine source/destination states remain the engine's responsibility. Only the
// mod-owned bank is transitioned, returning to COMMON after every operation.
// No implicit decay between eyes/command lists in one submission is assumed.
inline void save(ID3D12GraphicsCommandList* list,ID3D12Resource* bank,ID3D12Resource* source) {
    transition(list,bank,D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_COPY_DEST);
    list->CopyResource(bank,source);
    transition(list,bank,D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_COMMON);
}
inline void restore(ID3D12GraphicsCommandList* list,ID3D12Resource* target,ID3D12Resource* bank) {
    transition(list,bank,D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_COPY_SOURCE);
    list->CopyResource(target,bank);
    transition(list,bank,D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_COMMON);
}
}
