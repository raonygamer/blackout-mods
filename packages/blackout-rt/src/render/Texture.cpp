#include "Texture.hpp"

namespace rt
{
    bool Texture::create(const blackout::SceneFrame& frame, std::uint32_t width, std::uint32_t height, DXGI_FORMAT format)
    {
        release(frame);
        const D3D12_HEAP_PROPERTIES heap{ D3D12_HEAP_TYPE_DEFAULT };
        const D3D12_RESOURCE_DESC description{ D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, width, height, 1, 1, format, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS };
        m_State = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        return SUCCEEDED(frame.Device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &description, m_State, nullptr, IID_PPV_ARGS(&m_Resource)));
    }

    void Texture::release(const blackout::SceneFrame& frame)
    {
        if (m_Resource)
            frame.retain(m_Resource.Get());
        m_Resource.Reset();
    }

    void Texture::read(ID3D12GraphicsCommandList* commands)
    {
        to(commands, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    }

    void Texture::write(ID3D12GraphicsCommandList* commands)
    {
        to(commands, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    }

    void Texture::to(ID3D12GraphicsCommandList* commands, D3D12_RESOURCE_STATES state)
    {
        if (state != m_State)
            transition(commands, m_Resource.Get(), m_State, state);
        else if (state == D3D12_RESOURCE_STATE_UNORDERED_ACCESS)
            finishWrites(commands, m_Resource.Get());
        m_State = state;
    }
}
