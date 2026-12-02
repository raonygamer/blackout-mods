#pragma once

#include <blackout/RetailGameState.hpp>

namespace gameplay
{
    // US XBE mission selector: eight mission IDs per difficulty, 32-byte unlock records.
    struct MissionUnlock
    {
        std::uint8_t Enabled;
        blackout::Padding<31> Unknown;
    };

    struct MissionSelection
    {
        static constexpr unsigned MissionCount = 8;
        static constexpr unsigned BlackOpsDifficulty = 3;
        static constexpr blackout::GPointer<std::uint8_t> MissionIDs{ 0x288648 };
        static constexpr blackout::GPointer<MissionUnlock> Unlocks{ 0x2D0D9E };
        // The retail loadout checks the final Black Ops mission result for the campaign reward.
        static constexpr blackout::GPointer<const std::int32_t> FinalBlackOpsResult{ 0x2D1164 };
        static constexpr std::int32_t Completed = 2;
        static constexpr std::uint32_t StartMission = 0x124CF0;
        static constexpr std::uint32_t LoadWeapon = 0x1F3CC0;
        static constexpr std::uint32_t AfterDifficultySelection = 0x124F22;
        static constexpr std::uint32_t AfterLoadoutSelection = 0x1EE21F;

        static bool available(const retail::Game& game)
        {
            if (game.Difficulty > BlackOpsDifficulty || (game.Difficulty != BlackOpsDifficulty && *FinalBlackOpsResult < Completed))
                return false;
            for (unsigned i = 0; i < MissionCount; ++i)
                if (MissionIDs[i] == game.Level)
                    return Unlocks[game.Difficulty * MissionCount + i].Enabled == 1;
            return false;
        }
    };

    static_assert(sizeof(MissionUnlock) == 32);
}
