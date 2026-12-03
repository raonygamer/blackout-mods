#pragma once
#include "render/SurfaceHistory.hpp"

namespace rt
{
    // Spatiotemporal variance guided filtering of one noisy value per texel: reprojected accumulation,
    // a variance estimate and edge avoiding à-trous wavelet steps, the first of which feeds the history.
    class SVGF
    {
    public:
        // call once the surface history is prepared at this size
        bool begin(const blackout::SceneFrame& frame, const EffectPasses& passes, std::uint32_t width, std::uint32_t height);
        // records the filter over the signal and returns the result
        Texture& record(EffectPasses& passes, SurfaceHistory& surfaces, Texture& noisy, std::uint32_t steps);
        void release(const blackout::SceneFrame& frame);

    private:
        ComPtr<ID3D12PipelineState> m_Temporal, m_Variance, m_Wavelet;
        Texture m_History, m_Moments[2], m_Work[2];
        std::uint32_t m_Width{}, m_Height{}, m_Index{};
    };
}
