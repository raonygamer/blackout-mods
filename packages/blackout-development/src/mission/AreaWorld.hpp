#pragma once
#include <array>
#include <blackout/GFunction.hpp>
#include <blackout/RetailGameState.hpp>

namespace development
{
    // US retail layouts consumed by the unit selector, streaming tick and player spawn.
    struct MissionDefinition
    {
        blackout::Padding<0x10> BeforeIdentity;
        std::uint8_t Level, UnitCount, Flags;
        blackout::Padding<0x24 - 0x13> Remaining;
    };

    struct AreaSpawn
    {
        blackout::Padding<0x30> BeforePosition;
        std::array<float, 4> PositionAndHeading;
    };

    struct AreaStage
    {
        blackout::Padding<4> Header;
        blackout::GPointer<AreaSpawn> Spawn;
    };

    struct AreaSlot
    {
        static constexpr int Ready = 0x1C;
        static constexpr int Released = 0x37;
        static constexpr blackout::GFunction<bool(blackout::GPointer<AreaSlot>)> Release{ 0x1EB6B0 };
        std::int32_t State, Requested, Resident;
        blackout::Padding<4> BeforeStage;
        blackout::GPointer<AreaStage> Stage;
        blackout::Padding<0x38 - 0x14> BeforeActive;
        std::uint8_t Active;
        blackout::Padding<0x880 - 0x39> Remaining;

        bool settled() const
        {
            return (State == Ready && Requested == Resident) || ((State == Released || State == 1) && Requested == -1 && Resident == -1);
        }
    };

    struct AreaPlayer
    {
        blackout::Padding<0xA0> BeforePosition;
        std::array<float, 3> Position;
    };

    struct AreaWorld
    {
        static constexpr std::uint32_t ActivateNext = 0x1C7620;
        static constexpr std::uint32_t AdvanceToNext = 0x1B73B0;
        static constexpr blackout::GFunction<void()> PositionActor{ 0x1CCCA0 };
        blackout::Padding<0x30> BeforePlayer;
        AreaPlayer Player;
        blackout::Padding<0x49D0 - 0x30 - sizeof(AreaPlayer)> BeforeSlots;
        std::array<AreaSlot, 2> Slots;
        blackout::Padding<0x10> BeforeState;
        std::int32_t State;
        blackout::Padding<4> BeforeTransition;
        std::uint32_t Transition;
        std::uint8_t Level;
        blackout::Padding<3> BeforeUnit;
        std::int32_t Unit;
        blackout::GPointer<MissionDefinition> Mission;

        static blackout::GPointer<AreaWorld> current()
        {
            return blackout::GPointer<AreaWorld>((*retail::World::Current).address());
        }

        unsigned slotFor(unsigned unit) const
        {
            return (unit + !(Mission->Flags & 1)) % 2;
        }
    };

    struct GameplayTransition
    {
        blackout::Padding<0x20F78> BeforeGameplay;
        std::uint32_t GameplayState;
        blackout::Padding<0x21070 - 0x20F7C> BeforeState;
        blackout::GPointer<void> State, Next;
    };

    static_assert(sizeof(MissionDefinition) == 0x24 && sizeof(AreaSlot) == 0x880);
    static_assert(offsetof(AreaWorld, Slots) == 0x49D0 && offsetof(AreaWorld, Unit) == 0x5AF0);
    static_assert(offsetof(GameplayTransition, Next) == 0x21074);
}
