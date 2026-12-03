#pragma once
#include <blackout/GPointer.hpp>
#include <blackout/Padding.hpp>
#include <cstdint>
#include <string_view>

namespace gameplay
{
    // US default.xbe. The game names weapons with 12 base-40 characters packed into 64 bits.
    consteval std::uint64_t weaponID(std::string_view name)
    {
        constexpr std::string_view alphabet = " -/0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_";
        std::uint64_t id = 0;
        for (std::size_t i = 0; i < 12; ++i)
            id = id * alphabet.size() + alphabet.find(i < name.size() ? name[i] : ' ');
        return id;
    }

    static_assert(weaponID("BG1_PST") == 0x544614B7182C0000ull && weaponID("BG1_BNS") == 0x5446129C3E9D8000ull);

    struct WeaponDefinition;

    // The weapons loaded for the current level.
    struct LevelWeapon
    {
        std::uint64_t ID;
        blackout::GPointer<WeaponDefinition> Definition;
        blackout::Padding<20> Unknown;
    };

    struct LevelWeapons
    {
        std::uint8_t Unknown, Count;
        blackout::Padding<2> Padding;
        blackout::GPointer<LevelWeapon> Entries;
    };

    struct Arsenal
    {
        static const blackout::GPointer<blackout::GPointer<Arsenal>> Current;
        blackout::GPointer<LevelWeapons> Weapons;
    };

    inline constexpr blackout::GPointer<blackout::GPointer<Arsenal>> Arsenal::Current{ 0x2D12D0 };
    static_assert(sizeof(LevelWeapon) == 32 && offsetof(LevelWeapon, Definition) == 8 && offsetof(LevelWeapons, Entries) == 4);

    // What the firing routine hands to both bullet routines.
    struct Shot
    {
        blackout::Padding<8> Unknown;
        blackout::GPointer<WeaponDefinition> Definition;
    };

    static_assert(offsetof(Shot, Definition) == 8);

    struct Ballistics
    {
        // Starts a travelling bullet, used for the player's shots. Its fourth stack argument is the speed in m/s.
        static constexpr std::uint32_t LaunchBullet = 0x1DB7B0;
        static constexpr std::uint32_t LaunchShot = 1 * sizeof(std::uint32_t), LaunchSpeed = 4 * sizeof(std::uint32_t);
        // Queues an enemy hit beyond 20 m, waiting distance / BulletSpeed seconds. Nearer hits land at once.
        static constexpr std::uint32_t DelayImpact = 0x1BAA40;
        static constexpr std::uint32_t DelayShot = 1 * sizeof(std::uint32_t), DelayDistance = 2 * sizeof(std::uint32_t);
        // The one speed the game gives enemy bullets, built into that delay.
        static constexpr float BulletSpeed = 144;
    };
}
