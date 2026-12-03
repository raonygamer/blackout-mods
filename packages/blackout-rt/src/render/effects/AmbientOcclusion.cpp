#include "AmbientOcclusion.hpp"
#include "CompositePixel.h"
#include "CompositeVertex.h"
#include "Guides.h"
#include "Occlusion.h"
#include "Refine.h"
#include <cmath>

namespace rt
{
    namespace
    {
        struct Preset
        {
            std::uint32_t PixelsPerTexel, Rays, Steps, Reach;
        };

        constexpr Preset s_Presets[]{
            { 2, 1, 3, 1 }, // low
            { 2, 2, 4, 1 }, // medium
            { 1, 1, 4, 2 }, // high
            { 1, 3, 5, 2 }  // ultra
        };
        static_assert(std::size(s_Presets) == static_cast<std::size_t>(Quality::Count));
    }

    bool AmbientOcclusion::prepare(ID3D12Device* device)
    {
        if (!m_Passes.prepare(device, OcclusionShader))
            return false;
        if (!m_Guides)
            m_Guides = m_Passes.compute(device, GuidesShader);
        if (!m_Trace)
            m_Trace = m_Passes.compute(device, OcclusionShader);
        if (!m_Refine)
            m_Refine = m_Passes.compute(device, RefineShader);
        return m_Guides && m_Trace && m_Refine;
    }

    // new images hold no history: committed resources start out zeroed, which reads as no frames
    bool AmbientOcclusion::configureRefinement(const blackout::SceneFrame& frame, std::uint32_t width, std::uint32_t height)
    {
        if (width == m_RefinedWidth && height == m_RefinedHeight && m_Refined[0].resource() && m_Refined[1].resource())
            return true;
        m_RefinedWidth = m_RefinedHeight = 0;
        for (auto& refined : m_Refined)
            if (!refined.create(frame, width, height, DXGI_FORMAT_R16G16B16A16_FLOAT))
                return false;
        m_RefinedWidth = width;
        m_RefinedHeight = height;
        return true;
    }

    ID3D12PipelineState* AmbientOcclusion::composite(ID3D12Device* device, DXGI_FORMAT format, UINT samples, bool shown)
    {
        auto [entry, added] = m_Composites.try_emplace({ format, samples, shown });
        if (!added)
            return entry->second.Get();
        D3D12_GRAPHICS_PIPELINE_STATE_DESC description{};
        description.pRootSignature = m_Passes.root();
        description.VS = { CompositeVertex, sizeof(CompositeVertex) };
        description.PS = { CompositePixel, sizeof(CompositePixel) };
        auto& blend = description.BlendState.RenderTarget[0];
        // multiplied into the picture, or written over it to be looked at
        blend = { shown ? FALSE : TRUE, FALSE, D3D12_BLEND_ZERO, D3D12_BLEND_SRC_COLOR, D3D12_BLEND_OP_ADD, D3D12_BLEND_ZERO, D3D12_BLEND_ONE, D3D12_BLEND_OP_ADD,
                  D3D12_LOGIC_OP_NOOP, D3D12_COLOR_WRITE_ENABLE_RED | D3D12_COLOR_WRITE_ENABLE_GREEN | D3D12_COLOR_WRITE_ENABLE_BLUE };
        description.SampleMask = UINT_MAX;
        description.RasterizerState = { D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE };
        description.RasterizerState.DepthClipEnable = TRUE;
        description.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        description.NumRenderTargets = 1;
        description.RTVFormats[0] = format;
        description.SampleDesc.Count = samples;
        device->CreateGraphicsPipelineState(&description, IID_PPV_ARGS(&entry->second));
        return entry->second.Get();
    }

    void AmbientOcclusion::record(const blackout::SceneFrame& frame, const AccelerationStructures& scene, const ViewConstants& view, const RenderOptions& options)
    {
        const auto& preset = s_Presets[static_cast<std::size_t>(options.Quality)];
        const auto width = static_cast<std::uint32_t>(std::ceil(frame.ViewWidth / preset.PixelsPerTexel));
        const auto height = static_cast<std::uint32_t>(std::ceil(frame.ViewHeight / preset.PixelsPerTexel));
        const bool shown = options.Debug == DebugView::Mode::Occlusion;
        if (!prepare(frame.Device))
            return;
        auto* output = composite(frame.Device, static_cast<DXGI_FORMAT>(frame.ColourFormat), frame.Samples, shown);
        if (!output || !m_Denoiser.begin(frame, m_Passes, width, height))
            return;
        if (width != m_Width || height != m_Height || !m_Noisy.resource())
        {
            m_Width = m_Height = 0;
            if (!m_Noisy.create(frame, width, height, DXGI_FORMAT_R16G16_FLOAT))
                return;
            m_Width = width;
            m_Height = height;
        }
        // texels that stand for several pixels leave the thinnest surfaces to be traced pixel by pixel
        const bool refines = preset.PixelsPerTexel > 1;
        const auto viewWidth = static_cast<std::uint32_t>(std::ceil(frame.ViewWidth)), viewHeight = static_cast<std::uint32_t>(std::ceil(frame.ViewHeight));
        if (refines && !configureRefinement(frame, viewWidth, viewHeight))
            return;
        EffectConstants effect{};
        effect.Size[0] = width;
        effect.Size[1] = height;
        effect.Size[2] = preset.PixelsPerTexel;
        effect.Size[3] = frame.Samples;
        effect.Settings[0] = options.Radius;
        effect.Settings[1] = options.Strength;
        effect.Settings[2] = static_cast<float>(preset.Rays);
        effect.Sequence[0] = static_cast<std::uint32_t>(frame.Frame);
        effect.Sequence[1] = preset.Reach;
        if (!m_Surfaces.begin(frame, view, width, height, effect) || !m_Passes.begin(frame, view, effect, scene.scene()))
            return;
        m_Surfaces.record(m_Passes, m_Guides.Get());
        m_Passes.dispatch(m_Trace.Get(), { .Guides = &m_Surfaces.current(), .Output = &m_Noisy }, width, height);
        auto& filtered = m_Denoiser.record(m_Passes, m_Surfaces, m_Noisy, preset.Steps);
        Texture* refined{};
        if (refines)
        {
            m_Current ^= 1;
            refined = &m_Refined[m_Current];
            m_Passes.dispatch(m_Refine.Get(), { .Guides = &m_Surfaces.current(), .Signal = &filtered, .History = &m_Refined[m_Current ^ 1], .Output = refined }, viewWidth, viewHeight);
        }
        m_Passes.draw(output, { .Guides = &m_Surfaces.current(), .Signal = &filtered, .History = refined });
        m_Passes.end();
    }

    void AmbientOcclusion::release(const blackout::SceneFrame& frame)
    {
        m_Surfaces.release(frame);
        m_Denoiser.release(frame);
        m_Noisy.release(frame);
        for (auto& image : m_Refined)
            image.release(frame);
    }
}
