#pragma once
#include "DebugView.hpp"

namespace rt
{
    enum class Quality : std::uint32_t
    {
        Low,
        Medium,
        High,
        Ultra,
        Count
    };

    struct RenderOptions
    {
        bool Enabled{};
        DebugView::Mode Debug{};
        bool Occlusion{};
        rt::Quality Quality{ rt::Quality::Medium };
        float Radius{ 1.5f };  // world units the occlusion rays reach
        float Strength{ 1.f }; // how much of the traced occlusion darkens the picture
    };
}
