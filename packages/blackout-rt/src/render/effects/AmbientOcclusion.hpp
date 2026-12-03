#pragma once
#include "render/AccelerationStructures.hpp"
#include "render/RenderOptions.hpp"
#include "render/denoise/SVGF.hpp"
#include <array>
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
        bool configureRefinement(const blackout::SceneFrame& frame, std::uint32_t width, std::uint32_t height);
        ID3D12PipelineState* composite(ID3D12Device* device, DXGI_FORMAT format, UINT samples, bool shown);

        EffectPasses m_Passes;
        SurfaceHistory m_Surfaces;
        SVGF m_Denoiser;
        Texture m_Noisy;
        std::array<Texture, 2> m_Refined; // by pixel of the camera's area, this frame's and the last
        ComPtr<ID3D12PipelineState> m_Guides, m_Trace, m_Refine;
        std::map<std::tuple<DXGI_FORMAT, UINT, bool>, ComPtr<ID3D12PipelineState>> m_Composites;
        std::uint32_t m_Width{}, m_Height{}, m_RefinedWidth{}, m_RefinedHeight{}, m_Current{};
    };
}
