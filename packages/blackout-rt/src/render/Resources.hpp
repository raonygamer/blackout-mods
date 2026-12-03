#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <cstdint>
#include <d3d12.h>
#include <wrl/client.h>

namespace rt
{
    using Microsoft::WRL::ComPtr;

    // A committed buffer, null when the device has no room for it.
    ComPtr<ID3D12Resource> createBuffer(ID3D12Device* device, std::uint64_t bytes, D3D12_HEAP_TYPE heap, D3D12_RESOURCE_STATES state, D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE);
    void transition(ID3D12GraphicsCommandList* commands, ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after);
    // orders later access to an unordered access resource after earlier writes
    void finishWrites(ID3D12GraphicsCommandList* commands, ID3D12Resource* resource);
}
