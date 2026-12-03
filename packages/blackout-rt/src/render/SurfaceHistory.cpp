#include "SurfaceHistory.hpp"
#include <cstring>

namespace rt
{
    bool SurfaceHistory::begin(const blackout::SceneFrame& frame, const ViewConstants& view, std::uint32_t width, std::uint32_t height, EffectConstants& effect)
    {
        const bool resized = width != m_Width || height != m_Height || !m_Guides[0].resource() || !m_Guides[1].resource();
        if (resized)
        {
            m_Width = m_Height = 0;
            for (auto& guides : m_Guides)
                if (!guides.create(frame, width, height, DXGI_FORMAT_R16G16B16A16_FLOAT))
                    return false;
            m_Width = width;
            m_Height = height;
        }
        const bool follows = !resized && m_Last.Frame + 1 == frame.Frame && !std::memcmp(m_Last.Viewport, view.Viewport, sizeof(m_Last.Viewport));
        std::memcpy(effect.PreviousWorldToView, m_Last.View, sizeof(m_Last.View));
        std::memcpy(effect.PreviousProjectionXY, m_Last.ProjectionXY, sizeof(m_Last.ProjectionXY));
        effect.Settings[3] = follows ? 1.f : 0.f;
        m_Index ^= 1;
        std::memcpy(m_Last.View, frame.Camera.View, sizeof(m_Last.View));
        std::memcpy(m_Last.ProjectionXY, view.ProjectionXY, sizeof(m_Last.ProjectionXY));
        std::memcpy(m_Last.Viewport, view.Viewport, sizeof(m_Last.Viewport));
        m_Last.Frame = frame.Frame;
        return true;
    }

    void SurfaceHistory::record(EffectPasses& passes, ID3D12PipelineState* pipeline)
    {
        passes.dispatch(pipeline, { .Output = &current() }, m_Width, m_Height);
    }

    void SurfaceHistory::release(const blackout::SceneFrame& frame)
    {
        for (auto& guides : m_Guides)
            guides.release(frame);
        m_Last = {};
    }
}
