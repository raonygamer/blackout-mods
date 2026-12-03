#pragma once
#include "ActorLayout.hpp"
#include <blackout/GFunction.hpp>

namespace development
{
    // Moves characters with the routine the level uses to put them at a spawn point. Game thread only.
    class Placement
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static bool move(blackout::GPointer<Actor> actor, const std::array<float, 3>& feet, float heading);

    private:
        static constexpr blackout::GFunction<void()> s_Position{ 0x1CCCA0 }; // actor in ESI, position and heading in EBX
        static blackout::GPointer<std::array<float, 4>> s_Target;
    };
}
