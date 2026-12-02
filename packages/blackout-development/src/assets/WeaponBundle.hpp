#pragma once
#include <array>
#include <blackout/GFunction.hpp>
#include <blackout/Padding.hpp>
#include <span>

namespace development
{
    // US retail gun package. During relocation the relative dictionary and entry
    // offsets are replaced in place by 32-bit guest pointers.
    struct WeaponAsset
    {
        std::uint32_t IDLow, IDHigh;
        blackout::GPointer<void> Model;
        std::uint32_t Unknown;

        std::uint64_t id() const
        {
            return (std::uint64_t(IDHigh) << 32) | IDLow;
        }
    };

    struct WeaponDictionary
    {
        blackout::Padding<8> Header;
        std::uint32_t Count;
        blackout::GPointer<WeaponAsset> Entries;
    };

    struct WeaponBundle
    {
        blackout::GPointer<WeaponDictionary> Textures, Geometry;
        static bool valid(std::span<const std::uint8_t> bytes);
        static constexpr blackout::GFunction<void()> Relocate{ 0xB5F20 };
    };

    static_assert(sizeof(WeaponAsset) == 16 && offsetof(WeaponAsset, Model) == 8);
    static_assert(sizeof(WeaponDictionary) == 16 && offsetof(WeaponDictionary, Entries) == 12);
    static_assert(sizeof(WeaponBundle) == 8);

    struct ResourceDictionaries
    {
        using Slots = std::array<blackout::GPointer<WeaponDictionary>, 11>;
        Slots Textures, Geometry;
    };

    struct GameResources
    {
        static const blackout::GPointer<blackout::GPointer<GameResources>> Current;
        blackout::Padding<0xc64> Header;
        ResourceDictionaries Dictionaries;
    };

    inline constexpr blackout::GPointer<blackout::GPointer<GameResources>> GameResources::Current{ 0x2d45d8 };
    static_assert(offsetof(GameResources, Dictionaries) == 0xc64 && offsetof(ResourceDictionaries, Geometry) == 0x2c);
}
