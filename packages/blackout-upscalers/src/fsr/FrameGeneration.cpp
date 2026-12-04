#include "FrameGeneration.hpp"
#include "Lens.hpp"
#include <algorithm>
#include <format>

namespace upscalers
{
    namespace
    {
        // more frames than the host keeps in flight
        constexpr std::uint64_t s_Settled = 8;
        constexpr float s_BlackNits = 0.001f;
    }

    FrameGeneration::FrameGeneration(const blackout::ModAPI& api, const Library& library, const Settings& settings) :
        m_API(api),
        m_Library(library),
        m_Settings(settings)
    {
    }

    bool FrameGeneration::wanted() const
    {
        return m_Settings.generates();
    }

    bool FrameGeneration::create(const blackout::SwapChainRequest& request, IDXGISwapChain1** swapChain)
    {
        auto description = *request.Description;
        IDXGISwapChain4* chain = nullptr;
        ffxCreateContextDescFrameGenerationSwapChainVersionDX12 version{};
        version.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATIONSWAPCHAIN_VERSION_DX12;
        version.version = FFX_FRAMEGENERATION_SWAPCHAIN_DX12_VERSION;
        ffxCreateContextDescFrameGenerationSwapChainForHwndDX12 create{};
        create.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATIONSWAPCHAIN_FOR_HWND_DX12;
        create.header.pNext = &version.header;
        create.swapchain = &chain;
        create.hwnd = request.Window;
        create.desc = &description;
        create.dxgiFactory = request.Factory;
        create.gameQueue = request.Queue;
        const auto result = m_Library.CreateContext(&m_Chain, &create.header, nullptr);
        if (result != FFX_API_RETURN_OK || !chain)
        {
            m_API.log(std::format("FSR frame generation could not make its swap chain, code {}", result).c_str());
            m_Chain = {};
            return false;
        }
        m_SwapChain = chain;
        *swapChain = chain;
        return true;
    }

    void FrameGeneration::present(const blackout::PresentedFrame& frame)
    {
        destroyRetired(frame.Frame);
        if (m_Context.Handle && !fits(frame))
            retire(frame.Frame);
        const bool world = frame.World && (m_Context.Handle || prepare(frame));
        if (!m_Context.Handle)
            return;
        // history holds only across frames that follow each other
        const bool restart = !m_Generated || *m_Generated + 1 != frame.Frame || (world && frame.World->Reset);
        m_PeakNits = frame.PeakNits;
        if (!configure(world ? &frame : nullptr) || !world)
        {
            m_Generated.reset();
            return;
        }
        describeWorld(frame, restart);
    }

    void FrameGeneration::destroy()
    {
        if (m_Context.Handle)
        {
            stop();
            m_Library.DestroyContext(&m_Context.Handle, nullptr);
            m_Context = {};
        }
        for (auto& context : m_Retired)
            m_Library.DestroyContext(&context.Handle, nullptr);
        m_Retired.clear();
        m_SwapChain.Reset();
        if (m_Chain)
            m_Library.DestroyContext(&m_Chain, nullptr);
        m_Chain = {};
        m_Failed.reset();
        m_Generated.reset();
    }

    bool FrameGeneration::fits(const blackout::PresentedFrame& frame) const
    {
        const auto& made = m_Context.Made;
        return made.Width == frame.Width && made.Height == frame.Height && made.Format == frame.Format && made.HDR == frame.HDR &&
               (!frame.World || (frame.World->Sizes.RenderWidth <= made.RenderWidth && frame.World->Sizes.RenderHeight <= made.RenderHeight));
    }

    bool FrameGeneration::prepare(const blackout::PresentedFrame& frame)
    {
        const auto& sizes = frame.World->Sizes;
        const Shape shape{ frame.Width, frame.Height, frame.Format, std::max(frame.Width, sizes.RenderWidth), std::max(frame.Height, sizes.RenderHeight), frame.HDR };
        if (m_Failed && m_Failed->Width == shape.Width && m_Failed->Height == shape.Height && m_Failed->Format == shape.Format && m_Failed->RenderWidth == shape.RenderWidth &&
            m_Failed->RenderHeight == shape.RenderHeight)
            return false;
        ffxCreateContextDescFrameGenerationVersion version{};
        version.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATION_VERSION;
        version.version = FFX_FRAMEGENERATION_VERSION;
        ffxCreateBackendDX12Desc backend{};
        backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12;
        backend.header.pNext = &version.header;
        backend.device = frame.Device;
        ffxCreateContextDescFrameGeneration create{};
        create.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATION;
        create.header.pNext = &backend.header;
        create.flags = shape.HDR ? FFX_FRAMEGENERATION_ENABLE_HIGH_DYNAMIC_RANGE : 0;
        create.displaySize = { shape.Width, shape.Height };
        create.maxRenderSize = { shape.RenderWidth, shape.RenderHeight };
        create.backBufferFormat = ffxApiGetSurfaceFormatDX12(static_cast<DXGI_FORMAT>(shape.Format));
        const auto result = m_Library.CreateContext(&m_Context.Handle, &create.header, nullptr);
        if (result != FFX_API_RETURN_OK)
        {
            m_API.log(std::format("FSR frame generation context failed with code {} for {}x{}", result, shape.Width, shape.Height).c_str());
            m_Context = {};
            m_Failed = shape;
            return false;
        }
        m_Context.Made = shape;
        m_Generated.reset();
        m_API.log(std::format("FSR generates frames at {}x{}{}", shape.Width, shape.Height, shape.HDR ? " in HDR10" : "").c_str());
        return true;
    }

    bool FrameGeneration::configure(const blackout::PresentedFrame* frame)
    {
        ffxConfigureDescFrameGeneration description{};
        description.header.type = FFX_API_CONFIGURE_DESC_TYPE_FRAMEGENERATION;
        description.swapChain = m_SwapChain.Get();
        description.frameGenerationCallback = generate;
        description.frameGenerationCallbackUserContext = this;
        description.frameGenerationEnabled = frame != nullptr;
        if (frame)
        {
            if (frame->HUDLess)
                description.HUDLessColor = ffxApiGetResourceDX12(frame->HUDLess, FFX_API_RESOURCE_STATE_PIXEL_COMPUTE_READ);
            description.generationRect = { 0, 0, static_cast<std::int32_t>(frame->Width), static_cast<std::int32_t>(frame->Height) };
        }
        else
        {
            description.generationRect = { 0, 0, static_cast<std::int32_t>(m_Context.Made.Width), static_cast<std::int32_t>(m_Context.Made.Height) };
        }
        description.frameID = ++m_ID;
        const auto result = m_Library.Configure(&m_Context.Handle, &description.header);
        if (result != FFX_API_RETURN_OK)
            m_API.log(std::format("FSR frame generation could not be configured, code {}", result).c_str());
        return result == FFX_API_RETURN_OK;
    }

    void FrameGeneration::describeWorld(const blackout::PresentedFrame& frame, bool restart)
    {
        const auto& world = *frame.World;
        const auto camera = lens(world.Camera);
        ffxDispatchDescFrameGenerationPrepareV2 dispatch{};
        dispatch.header.type = FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATION_PREPARE_V2;
        dispatch.frameID = m_ID;
        dispatch.commandList = frame.Commands;
        dispatch.renderSize = { world.Sizes.RenderWidth, world.Sizes.RenderHeight };
        dispatch.jitterOffset = { world.Plan.JitterX, world.Plan.JitterY };
        dispatch.motionVectorScale = { 1.f, 1.f };
        dispatch.frameTimeDelta = world.Milliseconds;
        dispatch.reset = restart;
        dispatch.cameraNear = camera.Near;
        dispatch.cameraFar = camera.Far;
        dispatch.cameraFovAngleVertical = camera.FieldOfView;
        dispatch.viewSpaceToMetersFactor = 1.f;
        dispatch.depth = ffxApiGetResourceDX12(world.Depth, FFX_API_RESOURCE_STATE_PIXEL_COMPUTE_READ);
        dispatch.motionVectors = ffxApiGetResourceDX12(world.Motion, FFX_API_RESOURCE_STATE_PIXEL_COMPUTE_READ);
        // the view matrix turns world rows into view space: its columns are the camera's axes
        const float* view = world.Camera.View;
        for (int axis = 0; axis < 3; ++axis)
        {
            dispatch.cameraRight[axis] = view[axis * 4];
            dispatch.cameraUp[axis] = view[axis * 4 + 1];
            dispatch.cameraForward[axis] = view[axis * 4 + 2];
            dispatch.cameraPosition[axis] = -(view[12] * view[axis * 4] + view[13] * view[axis * 4 + 1] + view[14] * view[axis * 4 + 2]);
        }
        const auto result = m_Library.Dispatch(&m_Context.Handle, &dispatch.header);
        if (result == FFX_API_RETURN_OK)
        {
            m_Generated = frame.Frame;
            return;
        }
        m_API.log(std::format("FSR frame generation preparation failed with code {}", result).c_str());
        m_Generated.reset();
        configure(nullptr);
    }

    void FrameGeneration::stop()
    {
        configure(nullptr);
        ffxDispatchDescFrameGenerationSwapChainWaitForPresentsDX12 wait{};
        wait.header.type = FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATIONSWAPCHAIN_WAIT_FOR_PRESENTS_DX12;
        m_Library.Dispatch(&m_Chain, &wait.header);
        m_Generated.reset();
    }

    void FrameGeneration::retire(std::uint64_t frame)
    {
        stop();
        m_Context.Retired = frame;
        m_Retired.push_back(m_Context);
        m_Context = {};
    }

    void FrameGeneration::destroyRetired(std::uint64_t frame)
    {
        std::erase_if(m_Retired, [&](Context& context)
        {
            if (frame < context.Retired + s_Settled)
                return false;
            m_Library.DestroyContext(&context.Handle, nullptr);
            return true;
        });
    }

    ffxReturnCode_t FrameGeneration::generate(ffxDispatchDescFrameGeneration* dispatch, void* self)
    {
        auto& generation = *static_cast<FrameGeneration*>(self);
        if (generation.m_Context.Made.HDR)
        {
            dispatch->backbufferTransferFunction = FFX_API_BACKBUFFER_TRANSFER_FUNCTION_PQ;
            dispatch->minMaxLuminance[0] = s_BlackNits;
            dispatch->minMaxLuminance[1] = generation.m_PeakNits;
        }
        return generation.m_Library.Dispatch(&generation.m_Context.Handle, &dispatch->header);
    }
}
