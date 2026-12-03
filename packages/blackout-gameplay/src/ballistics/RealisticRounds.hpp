#pragma once
#include "MuzzleVelocities.hpp"
#include <atomic>
#include <blackout/ModAPI.hpp>

namespace gameplay
{
    // Gives the player's and the enemies' bullets the muzzle velocity of the weapon that fired them.
    class RealisticRounds
    {
    public:
        static bool publish(const blackout::ModAPI& api);

    private:
        static RealisticRounds s_Instance;
        const blackout::ModAPI* m_API{};
        blackout::GuestFunction m_LaunchBullet{};
        blackout::GuestFunction m_DelayImpact{};
        std::atomic<std::uint32_t> m_Reported{};
        const MuzzleVelocity* velocity(std::uint32_t shot);
        void launchBullet(X86Context& cpu, std::uint8_t* base);
        void delayImpact(X86Context& cpu, std::uint8_t* base);
    };
}
