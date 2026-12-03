#include "Upscaling.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <upscalers/include/ffx_upscale.h>

namespace upscalers
{
    namespace
    {
        // more frames than the host keeps in flight
        constexpr std::uint64_t s_Settled = 8;

        float halton(std::uint64_t index, std::uint64_t base)
        {
            float result = 0, fraction = 1;
            for (; index; index /= base)
            {
                fraction /= static_cast<float>(base);
                result += fraction * static_cast<float>(index % base);
            }
            return result;
        }

        bool same(const blackout::UpscaleSizes& a, const blackout::UpscaleSizes& b)
        {
            return a.RenderWidth == b.RenderWidth && a.RenderHeight == b.RenderHeight && a.OutputWidth == b.OutputWidth && a.OutputHeight == b.OutputHeight;
        }
    }

    Upscaling::Upscaling(const blackout::ModAPI& api, const Library& library, Settings& settings) :
        m_API(api),
        m_Library(library),
        m_Settings(settings)
    {
    }

    bool Upscaling::plan(const blackout::UpscaleSizes& sizes, std::uint64_t frame, blackout::UpscalePlan& out)
    {
        destroyRetired(frame);
        if (!m_Settings.active() || (m_Failed && same(sizes, m_FailedSizes) && m_Settings.version() == m_FailedVersion))
        {
            m_Restart = true;
            return false;
        }
        // the render size need not have the window's shape, so the ratio per axis is that of the areas
        const float ratio = std::sqrt(static_cast<float>(sizes.RenderWidth) * static_cast<float>(sizes.RenderHeight) / (static_cast<float>(sizes.OutputWidth) * static_cast<float>(sizes.OutputHeight)));
        // FSR's sequence: Halton (2, 3), longer the further the picture is enlarged
        const auto phases = static_cast<std::uint64_t>(std::max(8.f, std::round(8.f / (ratio * ratio))));
        const auto index = m_Index++ % phases + 1;
        out = { halton(index, 2) - 0.5f, halton(index, 3) - 0.5f, std::log2(ratio) - 1.f };
        return true;
    }

    bool Upscaling::prepare(const blackout::UpscaleFrame& frame)
    {
        if (m_Device != frame.Device)
        {
            m_Device = frame.Device;
            m_Versions = m_Library.versions(frame.Device);
            for (const auto& version : m_Versions)
                m_API.log(std::format("FSR {} is available", version.Name).c_str());
            m_Settings.offer(m_Versions);
        }
        const auto version = m_Settings.version();
        if (m_Context.Handle && same(m_Context.Sizes, frame.Sizes) && m_Context.Version == version)
            return true;
        if (m_Context.Handle)
        {
            m_Context.Retired = frame.Frame;
            m_Retired.push_back(m_Context);
            m_Context = {};
        }
        ffxCreateBackendDX12Desc backend{};
        backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12;
        backend.device = frame.Device;
        ffxOverrideVersion override{};
        override.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
        override.versionId = version;
        if (version)
            backend.header.pNext = &override.header;
        ffxCreateContextDescUpscale description{};
        description.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
        description.header.pNext = &backend.header;
        // the game's picture is gamma encoded and carries no exposure
        description.flags = FFX_UPSCALE_ENABLE_AUTO_EXPOSURE | FFX_UPSCALE_ENABLE_NON_LINEAR_COLORSPACE;
        description.maxRenderSize = { frame.Sizes.RenderWidth, frame.Sizes.RenderHeight };
        description.maxUpscaleSize = { frame.Sizes.OutputWidth, frame.Sizes.OutputHeight };
        const auto result = m_Library.CreateContext(&m_Context.Handle, &description.header, nullptr);
        m_Failed = result != FFX_API_RETURN_OK;
        if (m_Failed)
        {
            m_API.log(std::format("FSR context failed with code {} for {}x{} to {}x{}", result, frame.Sizes.RenderWidth, frame.Sizes.RenderHeight, frame.Sizes.OutputWidth, frame.Sizes.OutputHeight).c_str());
            m_Context = {};
            m_FailedSizes = frame.Sizes;
            m_FailedVersion = version;
            return false;
        }
        m_Context.Sizes = frame.Sizes;
        m_Context.Version = version;
        const auto chosen = std::ranges::find(m_Versions, version, &Version::ID);
        m_API.log(std::format("FSR {} upscales {}x{} to {}x{}", chosen != m_Versions.end() ? chosen->Name : "default", frame.Sizes.RenderWidth, frame.Sizes.RenderHeight, frame.Sizes.OutputWidth, frame.Sizes.OutputHeight).c_str());
        m_Restart = true;
        return true;
    }

    bool Upscaling::record(const blackout::UpscaleFrame& frame)
    {
        if (!prepare(frame))
            return false;
        // a left-handed projection: z maps to Projection[10] + Projection[14] / z
        const float scale = frame.Camera.Projection[10], offset = frame.Camera.Projection[14];
        ffxDispatchDescUpscale dispatch{};
        dispatch.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
        dispatch.commandList = frame.Commands;
        dispatch.color = ffxApiGetResourceDX12(frame.Colour, FFX_API_RESOURCE_STATE_PIXEL_COMPUTE_READ);
        dispatch.depth = ffxApiGetResourceDX12(frame.Depth, FFX_API_RESOURCE_STATE_PIXEL_COMPUTE_READ);
        dispatch.motionVectors = ffxApiGetResourceDX12(frame.Motion, FFX_API_RESOURCE_STATE_PIXEL_COMPUTE_READ);
        dispatch.output = ffxApiGetResourceDX12(frame.Output, FFX_API_RESOURCE_STATE_UNORDERED_ACCESS);
        dispatch.jitterOffset = { frame.Plan.JitterX, frame.Plan.JitterY };
        dispatch.motionVectorScale = { 1.f, 1.f };
        dispatch.renderSize = { frame.Sizes.RenderWidth, frame.Sizes.RenderHeight };
        dispatch.upscaleSize = { frame.Sizes.OutputWidth, frame.Sizes.OutputHeight };
        dispatch.sharpness = m_Settings.sharpness();
        dispatch.enableSharpening = dispatch.sharpness > 0;
        dispatch.frameTimeDelta = frame.Milliseconds;
        dispatch.preExposure = 1.f;
        dispatch.reset = frame.Reset || m_Restart;
        dispatch.cameraNear = -offset / scale;
        dispatch.cameraFar = scale > 1.f ? scale * dispatch.cameraNear / (scale - 1.f) : 100000.f;
        dispatch.cameraFovAngleVertical = 2.f * std::atan(1.f / frame.Camera.Projection[5]);
        dispatch.viewSpaceToMetersFactor = 1.f;
        dispatch.flags = FFX_UPSCALE_FLAG_NON_LINEAR_COLOR_SRGB;
        const auto result = m_Library.Dispatch(&m_Context.Handle, &dispatch.header);
        if (result != FFX_API_RETURN_OK)
        {
            m_API.log(std::format("FSR dispatch failed with code {}", result).c_str());
            m_Failed = true;
            m_FailedSizes = frame.Sizes;
            m_FailedVersion = m_Context.Version;
            return false;
        }
        m_Restart = false;
        return true;
    }

    void Upscaling::destroyRetired(std::uint64_t frame)
    {
        std::erase_if(m_Retired, [&](Context& context)
        {
            if (frame < context.Retired + s_Settled)
                return false;
            m_Library.DestroyContext(&context.Handle, nullptr);
            return true;
        });
    }
}
