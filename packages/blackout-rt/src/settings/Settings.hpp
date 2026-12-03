#pragma once
#include "render/Renderer.hpp"
#include <blackout/ModAPI.hpp>

namespace rt
{
    // The rows under Options > DISPLAY > GRAPHICS > RAY TRACING and the choices they keep.
    class Settings
    {
    public:
        static bool publish(const blackout::ModAPI& api, const Renderer& renderer);
        static RenderOptions options();
    };
}
