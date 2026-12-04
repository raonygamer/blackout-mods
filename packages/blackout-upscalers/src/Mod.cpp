#include "fsr/FrameGeneration.hpp"
#include "fsr/Library.hpp"
#include "fsr/Upscaling.hpp"
#include "settings/Settings.hpp"
#include <blackout/LocalizationAssets.hpp>
#include <blackout/ModAPI.hpp>
#include <filesystem>
#include <memory>

namespace
{
    upscalers::Library s_Library;
    upscalers::Settings s_Settings;
    // lives as long as the process: its contexts may still be in use by the GPU when the game closes
    upscalers::Upscaling* s_Upscaling{};
    upscalers::FrameGeneration* s_Generation{};

    constexpr blackout::Upscaler s_Upscaler{
        []
    {
        return s_Settings.renderRatio();
    },
        [](const blackout::UpscaleSizes& sizes, std::uint64_t frame, blackout::UpscalePlan& out)
    {
        return s_Upscaling->plan(sizes, frame, out);
    },
        [](const blackout::UpscaleFrame& frame)
    {
        return s_Upscaling->record(frame);
    }
    };

    constexpr blackout::FrameGenerator s_Generator{
        []
    {
        return s_Generation->wanted();
    },
        [](const blackout::SwapChainRequest& request, IDXGISwapChain1** swapChain)
    {
        return s_Generation->create(request, swapChain);
    },
        [](const blackout::PresentedFrame& frame)
    {
        s_Generation->present(frame);
    },
        []
    {
        s_Generation->destroy();
    }
    };
}

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory)
{
    if (!blackout::compatible(api) || !directory)
        return false;
    const bool loaded = s_Library.load(std::filesystem::path(reinterpret_cast<const char8_t*>(directory)) / "assets" / "fidelityfx");
    if (!loaded)
        api->log("AMD's FSR libraries could not be loaded");
    if (!blackout::LocalizationAssets::publish(*api, "assets/translations/menu.json") || !s_Settings.publish(*api, loaded, s_Library.generates()))
        return false;
    if (!loaded)
        return true;
    s_Upscaling = std::make_unique<upscalers::Upscaling>(*api, s_Library, s_Settings).release();
    if (!api->publishService(blackout::UpscalerService, &s_Upscaler))
        return false;
    if (!s_Library.generates())
        return true;
    s_Generation = std::make_unique<upscalers::FrameGeneration>(*api, s_Library, s_Settings).release();
    return api->publishService(blackout::FrameGeneratorService, &s_Generator);
}
