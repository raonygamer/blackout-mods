#include "SVGF.hpp"
#include "Temporal.h"
#include "Variance.h"
#include "Wavelet.h"

namespace rt
{
    bool SVGF::begin(const blackout::SceneFrame& frame, const EffectPasses& passes, std::uint32_t width, std::uint32_t height)
    {
        if (!m_Temporal)
            m_Temporal = passes.compute(frame.Device, TemporalShader);
        if (!m_Variance)
            m_Variance = passes.compute(frame.Device, VarianceShader);
        if (!m_Wavelet)
            m_Wavelet = passes.compute(frame.Device, WaveletShader);
        if (!m_Temporal || !m_Variance || !m_Wavelet)
            return false;
        if (width == m_Width && height == m_Height && m_History.resource())
            return true;
        m_Width = m_Height = 0;
        for (auto* signal : { &m_History, &m_Work[0], &m_Work[1] })
            if (!signal->create(frame, width, height, DXGI_FORMAT_R16G16_FLOAT))
                return false;
        for (auto& moments : m_Moments)
            if (!moments.create(frame, width, height, DXGI_FORMAT_R16G16B16A16_FLOAT))
                return false;
        m_Width = width;
        m_Height = height;
        return true;
    }

    Texture& SVGF::record(EffectPasses& passes, SurfaceHistory& surfaces, Texture& noisy, std::uint32_t steps)
    {
        m_Index ^= 1;
        auto& moments = m_Moments[m_Index];
        auto* guides = &surfaces.current();
        passes.dispatch(m_Temporal.Get(), { .Guides = guides, .PreviousGuides = &surfaces.previous(), .Signal = &noisy, .History = &m_History, .Moments = &m_Moments[m_Index ^ 1], .Output = &m_Work[0], .SecondOutput = &moments }, m_Width, m_Height);
        passes.dispatch(m_Variance.Get(), { .Guides = guides, .Signal = &m_Work[0], .Moments = &moments, .Output = &m_Work[1] }, m_Width, m_Height);
        auto* input = &m_Work[1];
        for (std::uint32_t step = 0; step < steps; ++step)
        {
            auto* output = step == 0 ? &m_History : input == &m_Work[0] ? &m_Work[1]
                                                                        : &m_Work[0];
            passes.dispatch(m_Wavelet.Get(), { .Guides = guides, .Signal = input, .Output = output }, m_Width, m_Height, 1u << step);
            input = output;
        }
        return *input;
    }

    void SVGF::release(const blackout::SceneFrame& frame)
    {
        for (auto* texture : { &m_History, &m_Moments[0], &m_Moments[1], &m_Work[0], &m_Work[1] })
            texture->release(frame);
    }
}
