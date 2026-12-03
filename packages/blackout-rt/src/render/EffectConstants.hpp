#pragma once
#include <cstdint>

namespace rt
{
    // shaders/Effect.hlsli
    struct EffectConstants
    {
        float PreviousWorldToView[16];
        float PreviousProjectionXY[4];
        std::uint32_t Size[4];
        float Settings[4];
        std::uint32_t Sequence[4];
    };

    static_assert(sizeof(EffectConstants) == 128);
}
