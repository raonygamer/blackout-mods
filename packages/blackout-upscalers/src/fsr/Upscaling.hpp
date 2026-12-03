#pragma once
#include "Library.hpp"
#include "settings/Settings.hpp"
#include <blackout/ModAPI.hpp>
#include <blackout/Upscaling.hpp>
#include <d3d12.h>
#include <vector>

namespace upscalers
{
    // The upscaler the host asks: the jitter of each frame and the FSR context that resolves it. All of it
    // runs on the render thread.
    class Upscaling
    {
    public:
        Upscaling(const blackout::ModAPI& api, const Library& library, Settings& settings);
        bool plan(const blackout::UpscaleSizes& sizes, std::uint64_t frame, blackout::UpscalePlan& out);
        bool record(const blackout::UpscaleFrame& frame);

    private:
        struct Context
        {
            ffxContext Handle{};
            blackout::UpscaleSizes Sizes{};
            std::uint64_t Version{};
            std::uint64_t Retired{}; // the frame that replaced it
        };

        // the context for this frame's sizes and the chosen version, made when either changed
        bool prepare(const blackout::UpscaleFrame& frame);
        // contexts replaced long enough ago that the GPU is done with them
        void destroyRetired(std::uint64_t frame);

        const blackout::ModAPI& m_API;
        const Library& m_Library;
        Settings& m_Settings;
        Context m_Context;
        std::vector<Context> m_Retired;
        std::vector<Version> m_Versions;
        ID3D12Device* m_Device{};
        std::uint64_t m_Index{};
        bool m_Restart{ true }, m_Failed{};
        blackout::UpscaleSizes m_FailedSizes{};
        std::uint64_t m_FailedVersion{};
    };
}
