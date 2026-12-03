#include "Placement.hpp"
#include <blackout/GAllocator.hpp>

namespace development
{
    blackout::GPointer<std::array<float, 4>> Placement::s_Target{};

    bool Placement::initialize(const blackout::ModAPI& api)
    {
        return blackout::bindGuestMemory(api);
    }

    bool Placement::move(blackout::GPointer<Actor> actor, const std::array<float, 3>& feet, float heading)
    {
        if (!actor)
            return false;
        if (!s_Target)
        {
            // the routine loads the row with aligned moves; the block lives as long as the game
            constexpr unsigned alignment = 16;
            const auto block = blackout::GAllocator::allocate(sizeof(std::array<float, 4>) + alignment - 1);
            if (!block)
                return false;
            s_Target = blackout::GPointer<std::array<float, 4>>((block.address() + alignment - 1) & ~(alignment - 1));
        }
        *s_Target = { feet[0], feet[1], feet[2], heading };
        s_Position.withRegisters({ { blackout::GuestRegister::ESI, actor.address() }, { blackout::GuestRegister::EBX, s_Target.address() } });
        return true;
    }
}
