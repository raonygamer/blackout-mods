#pragma once
#include "Library.hpp"
#include "settings/Settings.hpp"
#include <blackout/FrameGeneration.hpp>
#include <blackout/ModAPI.hpp>
#include <framegeneration/include/dx12/ffx_api_framegeneration_dx12.h>
#include <framegeneration/include/ffx_framegeneration.h>
#include <optional>
#include <vector>
#include <wrl/client.h>

namespace upscalers
{
    // FSR 3 frame generation: AMD's swap chain, which paces a generated frame before each of the game's, and the
    // context that generates it. All of it runs on the render thread.
    class FrameGeneration
    {
    public:
        FrameGeneration(const blackout::ModAPI& api, const Library& library, const Settings& settings);
        bool wanted() const;
        bool create(const blackout::SwapChainRequest& request, IDXGISwapChain1** swapChain);
        void present(const blackout::PresentedFrame& frame);
        void destroy();

    private:
        // what a context is made for
        struct Shape
        {
            std::uint32_t Width, Height, Format;
            std::uint32_t RenderWidth, RenderHeight; // the largest
            bool HDR;
        };

        struct Context
        {
            ffxContext Handle{};
            Shape Made{};
            std::uint64_t Retired{}; // the frame that replaced it
        };

        // the context holds for the back buffers, and for the render size of the world if there is one
        bool fits(const blackout::PresentedFrame& frame) const;
        bool prepare(const blackout::PresentedFrame& frame);
        // generation stopped and the presents it queued done
        void stop();
        void retire(std::uint64_t frame);
        void destroyRetired(std::uint64_t frame);
        bool configure(const blackout::PresentedFrame* frame);
        void describeWorld(const blackout::PresentedFrame& frame, bool restart);
        // AMD's swap chain calls it as it presents
        static ffxReturnCode_t generate(ffxDispatchDescFrameGeneration* dispatch, void* self);

        const blackout::ModAPI& m_API;
        const Library& m_Library;
        const Settings& m_Settings;
        ffxContext m_Chain{};
        Microsoft::WRL::ComPtr<IDXGISwapChain4> m_SwapChain;
        Context m_Context;
        std::vector<Context> m_Retired;
        std::optional<Shape> m_Failed;
        std::optional<std::uint64_t> m_Generated; // the host's frame last generated for
        std::uint64_t m_ID{};                     // counts configured frames, as AMD wants them
        float m_PeakNits{};
    };
}
