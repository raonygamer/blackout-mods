#pragma once
#include "EffectPasses.hpp"

namespace rt
{
    // The surfaces of this frame and the one before, and the camera that saw the earlier ones.
    class SurfaceHistory
    {
    public:
        // Prepares guides of this size and writes what is known about the previous frame into the
        // constants, whose history flag is set when it follows on from this one.
        bool begin(const blackout::SceneFrame& frame, const ViewConstants& view, std::uint32_t width, std::uint32_t height, EffectConstants& effect);
        // records the guides of this frame
        void record(EffectPasses& passes, ID3D12PipelineState* pipeline);
        void release(const blackout::SceneFrame& frame);

        Texture& current()
        {
            return m_Guides[m_Index];
        }

        Texture& previous()
        {
            return m_Guides[m_Index ^ 1];
        }

    private:
        struct Camera
        {
            float View[16]{};
            float ProjectionXY[4]{};
            float Viewport[4]{};
            std::uint64_t Frame{};
        };

        Texture m_Guides[2];
        Camera m_Last;
        std::uint32_t m_Width{}, m_Height{}, m_Index{};
    };
}
