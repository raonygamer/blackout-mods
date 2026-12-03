#pragma once
#include "Resources.hpp"
#include <blackout/ScenePass.hpp>

namespace rt
{
    // A 2D texture compute passes write and later passes read, and the state it was left in.
    class Texture
    {
    public:
        // replaces the texture, letting the frames in flight finish with the old one
        bool create(const blackout::SceneFrame& frame, std::uint32_t width, std::uint32_t height, DXGI_FORMAT format);
        void release(const blackout::SceneFrame& frame);
        void read(ID3D12GraphicsCommandList* commands);
        void write(ID3D12GraphicsCommandList* commands);

        ID3D12Resource* resource() const
        {
            return m_Resource.Get();
        }

    private:
        void to(ID3D12GraphicsCommandList* commands, D3D12_RESOURCE_STATES state);

        ComPtr<ID3D12Resource> m_Resource;
        D3D12_RESOURCE_STATES m_State{};
    };
}
