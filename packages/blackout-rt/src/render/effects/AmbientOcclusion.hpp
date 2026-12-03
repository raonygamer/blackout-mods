#pragma once
#include "render/AccelerationStructures.hpp"
#include "render/RenderOptions.hpp"
#include "render/denoise/SVGF.hpp"
#include <map>
#include <tuple>

namespace rt
{
    // Ray traced ambient occlusion of the level over the game's picture.
    class AmbientOcclusion
    {
    public:
        // records over the frame's colour, leaving both images in their states
        void record(const blackout::SceneFrame& frame, const AccelerationStructures& scene, const ViewConstants& view, const RenderOptions& options);
        void release(const blackout::SceneFrame& frame);

    private:
        bool prepare(ID3D12Device* device);
        ID3D12PipelineState* composite(ID3D12Device* device, DXGI_FORMAT format, UINT samples, bool shown);

        EffectPasses m_Passes;
        SurfaceHistory m_Surfaces;
        SVGF m_Denoiser;
        Texture m_Noisy;
        ComPtr<ID3D12PipelineState> m_Guides, m_Trace;
        std::map<std::tuple<DXGI_FORMAT, UINT, bool>, ComPtr<ID3D12PipelineState>> m_Composites;
        std::uint32_t m_Width{}, m_Height{};
    };
}
