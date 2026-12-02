#pragma once
#include <array>
#include <blackout/GFunction.hpp>
#include <blackout/Padding.hpp>
#include <string>

namespace development
{
    struct WeaponPickup
    {
        std::uint64_t Weapon, Model;
        std::uint8_t Index;
        blackout::Padding<7> Unknown;
    };

    struct PickupHeader
    {
        std::array<std::uint8_t, 5> Counts;
        blackout::Padding<3> Unknown;
        blackout::GPointer<WeaponPickup> Weapons;
        blackout::Padding<8> BeforeObjectives;
        blackout::GPointer<std::uint64_t> Objectives;
        unsigned count(unsigned kind) const;
        unsigned index(unsigned kind, unsigned variant) const;
    };

    struct PickupManager
    {
        static const blackout::GPointer<blackout::GPointer<PickupManager>> Current;
        blackout::Padding<0x5800> BeforeModels;
        blackout::GPointer<blackout::GPointer<void>> Models;
        blackout::Padding<0x40> BeforeHeader;
        blackout::GPointer<PickupHeader> Header;
    };

    inline constexpr blackout::GPointer<blackout::GPointer<PickupManager>> PickupManager::Current{ 0x2D0D64 };
    static_assert(offsetof(PickupManager, Header) == 0x5844 && offsetof(PickupHeader, Objectives) == 0x14 && sizeof(WeaponPickup) == 24);

    class PickupData
    {
    public:
        explicit PickupData(const blackout::ModAPI& api);
        unsigned count(unsigned category) const;
        bool available(unsigned category, unsigned variant) const;
        std::string name(unsigned category, unsigned variant) const;
        std::uint32_t identity() const;

    private:
        const blackout::ModAPI& m_API;
        blackout::GPointer<PickupManager> m_Manager;
        blackout::GPointer<PickupHeader> m_Header;
    };
}
