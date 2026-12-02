#pragma once
#include "CameraLayout.hpp"
#include <blackout/GFunction.hpp>

namespace development
{
    class PickupSpawner
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static int spawn(std::uint32_t kind, std::uint32_t variant);

    private:
        static constexpr blackout::GPointer<std::uint32_t> s_Manager{ 0x2D0D64 };
        static constexpr blackout::GFunction<void(std::uint32_t, std::uint32_t, blackout::GPointer<CameraMatrix>)> s_Spawn{ 0x1E1290 };
        static constexpr std::uint32_t s_AllocatePickup = 0x1CE380;
        static blackout::GuestFunction s_Allocate;
        static thread_local std::uint32_t* s_Result;
        static void allocate(X86Context* cpu, std::uint8_t* base);
    };
}
