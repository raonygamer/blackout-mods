#pragma once
#include "RetailBallistics.hpp"
#include <array>

namespace gameplay
{
    struct MuzzleVelocity
    {
        std::uint64_t Weapon;
        const char* Name;
        float Speed; // m/s
    };

    // Approximate muzzle velocities of the guns the game depicts, with their usual ammunition. Rockets and grenades are not listed.
    inline constexpr std::array s_MuzzleVelocities{
        MuzzleVelocity{ weaponID("BG1_PST"), "DC3 Elite", 425 }, // fictional: between a Beretta 92FS and a Desert Eagle
        MuzzleVelocity{ weaponID("BG1_GK1"), "Glock 17", 375 },
        MuzzleVelocity{ weaponID("BG1_MGN"), ".357 Magnum", 440 },
        MuzzleVelocity{ weaponID("BG1_SHG"), "SPAS-12", 400 },
        MuzzleVelocity{ weaponID("BG1_RM1"), "Remington 870", 400 },
        MuzzleVelocity{ weaponID("BG1_SMG"), "Uzi", 400 },
        MuzzleVelocity{ weaponID("BG1_SM3"), "MAC-10", 366 },
        MuzzleVelocity{ weaponID("BG1_MP1"), "MP5", 400 },
        MuzzleVelocity{ weaponID("BG1_P90"), "P90", 715 },
        MuzzleVelocity{ weaponID("BG1_ASR"), "G36C", 722 },
        MuzzleVelocity{ weaponID("BG1_AK1"), "AK-47", 715 },
        MuzzleVelocity{ weaponID("BG1_M16"), "M16A2", 948 },
        MuzzleVelocity{ weaponID("BG1_BNS"), "Silver M16A2", 948 },
        MuzzleVelocity{ weaponID("BG1_HVY"), "M249", 915 },
        MuzzleVelocity{ weaponID("BG1_SNR"), "Walther WA2000", 910 }, // .300 Winchester Magnum
    };
}
