#pragma once
#include <array>
#include <blackout/GPointer.hpp>
#include <blackout/Padding.hpp>
#include <blackout/RetailGameState.hpp>
#include <string_view>

namespace development
{
    // US retail character and AI layouts, read from the translated routines of image c5bfed25. Only fields in use are named.
    inline constexpr std::string_view s_ActorImage = "c5bfed25449c8212d7a976f15246e87ead57713f";
    inline constexpr unsigned s_BrainCount = 16, s_TargetCount = 3;

    struct EnemyBrain;

    struct WeaponSlot
    {
        blackout::Padding<0x18> BeforeAmmo;
        std::int16_t Ammo;
    };

    struct HeldWeapon
    {
        blackout::Padding<0xF4> BeforeSlot;
        blackout::GPointer<WeaponSlot> Slot;
    };

    struct Actor
    {
        static constexpr std::uint32_t Player = 2;
        static constexpr std::uint32_t Alive = 0;
        blackout::Padding<0xA0> BeforePosition;
        std::array<float, 4> Position;
        blackout::Padding<0x14> BeforeType;
        std::uint32_t Type;
        blackout::Padding<0x1D4> BeforeWeapon;
        blackout::GPointer<HeldWeapon> Weapon;
        blackout::Padding<0x50> BeforeHealth;
        float Health;
        blackout::Padding<0x28> BeforeSpawn;
        std::uint32_t SpawnRecord; // the command that made the character, read for as long as it lives
        blackout::Padding<0x04> BeforeBrain;
        blackout::GPointer<EnemyBrain> Brain;
        blackout::Padding<0x50> BeforeTargetID;
        std::int32_t TargetID; // index in the AI's table of things that can be targeted
        blackout::Padding<0x08> BeforeLife;
        std::uint32_t LifeState;
        blackout::Padding<0x14> BeforeGroup;
        std::uint32_t Group;
        blackout::Padding<0x552> BeforeInvulnerable;
        std::uint8_t Invulnerable; // player damage is ignored while set
    };

    struct TargetRecord
    {
        std::int32_t ID;
        blackout::Padding<2> BeforeVisible;
        std::uint8_t Visible;
        blackout::Padding<5> BeforeScore;
        float Score;
        blackout::Padding<0x08> BeforeDistance;
        float Distance;
        blackout::Padding<0x60 - 0x1C> Remaining;
    };

    struct EnemyBrain
    {
        static constexpr std::uint32_t Think = 0x1E5F70;    // thiscall, once a frame for each brain
        static constexpr std::uint32_t Score = 0x193CF0;    // record in EDI, target list on the stack
        static constexpr std::uint32_t Remember = 0x1A7930; // (target list, target ID, update position)
        static constexpr std::uint32_t Artificial = 1;
        blackout::Padding<0x88> BeforeInUse;
        std::uint8_t InUse;
        blackout::Padding<3> BeforeBody;
        blackout::GPointer<Actor> Body;
        std::uint32_t Kind;
        blackout::Padding<0x160 - 0x94> BeforeTargets;
        std::array<TargetRecord, s_TargetCount> Targets;
        std::int32_t Selected;
        blackout::Padding<0x648 - 0x284> BeforeBehaviour;
        std::uint32_t Behaviour; // address of the active firing behaviour inside this brain
        blackout::Padding<0x6DD - 0x64C> BeforeTrigger;
        std::uint8_t Trigger;
        blackout::Padding<0xCA8 - 0x6DE> BeforeType;
        std::uint32_t Type;
        blackout::Padding<0xED0 - 0xCAC> BeforeStack;
        std::array<std::uint32_t, 8> States;
        blackout::Padding<0x1390 - 0xEF0> BeforeDepth;
        std::uint32_t Depth;
        blackout::Padding<0x1F04 - 0x1394> BeforeIndex;
        std::uint32_t Index;
        blackout::Padding<0x1FD0 - 0x1F08> BeforeRemove;
        std::uint8_t Remove; // the level's own way of taking a character out
        blackout::Padding<0x1FE0 - 0x1FD1> Remaining;
    };

    struct AIManager
    {
        static const blackout::GPointer<blackout::GPointer<AIManager>> Current;
        blackout::Padding<0x2B00> BeforeBrains;
        std::array<EnemyBrain, s_BrainCount> Brains;
    };

    inline constexpr blackout::GPointer<blackout::GPointer<AIManager>> AIManager::Current{ 0x2D1988 };

    // The player's character is part of the world object.
    inline blackout::GPointer<Actor> playerActor()
    {
        const auto world = *retail::World::Current;
        if (!world)
            return {};
        const blackout::GPointer<Actor> player(world.address() + 0x30);
        return player->Type == Actor::Player ? player : blackout::GPointer<Actor>{};
    }

    inline const char* characterName(std::uint32_t type)
    {
        static constexpr std::array s_Squad{ "Matt", "Tom", "Cae" };
        static constexpr std::array s_Enemies{ "Regular", "Soldier", "Shock", "Large", "Shield", "Commando", "Elite" };
        if (type >= 0x1D && type <= 0x1F)
            return s_Squad[type - 0x1D];
        if (type >= 0x24 && type <= 0x2A)
            return s_Enemies[type - 0x24];
        return "Character";
    }

    static_assert(offsetof(Actor, Position) == 0xA0 && offsetof(Actor, Type) == 0xC4 && offsetof(Actor, Weapon) == 0x29C);
    static_assert(offsetof(Actor, Health) == 0x2F0 && offsetof(Actor, SpawnRecord) == 0x31C && offsetof(Actor, Brain) == 0x324 && offsetof(Actor, TargetID) == 0x378);
    static_assert(offsetof(Actor, LifeState) == 0x384 && offsetof(Actor, Group) == 0x39C && offsetof(Actor, Invulnerable) == 0x8F2);
    static_assert(offsetof(HeldWeapon, Slot) == 0xF4 && offsetof(WeaponSlot, Ammo) == 0x18);
    static_assert(sizeof(TargetRecord) == 0x60 && offsetof(TargetRecord, Visible) == 0x06 && offsetof(TargetRecord, Score) == 0x0C && offsetof(TargetRecord, Distance) == 0x18);
    static_assert(offsetof(EnemyBrain, InUse) == 0x88 && offsetof(EnemyBrain, Body) == 0x8C && offsetof(EnemyBrain, Targets) == 0x160);
    static_assert(offsetof(EnemyBrain, Selected) == 0x280 && offsetof(EnemyBrain, Behaviour) == 0x648 && offsetof(EnemyBrain, Trigger) == 0x6DD);
    static_assert(offsetof(EnemyBrain, Type) == 0xCA8 && offsetof(EnemyBrain, States) == 0xED0 && offsetof(EnemyBrain, Depth) == 0x1390);
    static_assert(offsetof(EnemyBrain, Index) == 0x1F04 && offsetof(EnemyBrain, Remove) == 0x1FD0 && sizeof(EnemyBrain) == 0x1FE0);
    static_assert(offsetof(AIManager, Brains) == 0x2B00);
}
