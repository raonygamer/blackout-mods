#pragma once
#include "render/Renderer.hpp"
#include <blackout/ModAPI.hpp>

namespace rt
{
    // The LIGHTMAPS row under Options > DISPLAY > GRAPHICS, the rows of its RAY TRACING page, and their choices.
    class Settings
    {
    public:
        static bool publish(const blackout::ModAPI& api, const Renderer& renderer);
        static RenderOptions options();
    };
}
