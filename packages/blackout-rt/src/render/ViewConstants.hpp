#pragma once
#include <blackout/ScenePass.hpp>
#include <cstdint>

namespace rt
{
    // shaders/View.hlsli
    struct ViewConstants
    {
        float ViewToWorld[16];
        float ProjectionXY[4];
        float DepthTerms[4];
        float Viewport[4];
        std::uint32_t Options[4];

        // false for a camera that cannot be inverted
        static bool from(const blackout::SceneFrame& frame, ViewConstants& out);
    };

    static_assert(sizeof(ViewConstants) == 128);
}
