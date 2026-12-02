#include "PickupData.hpp"
#include "assets/WeaponBundle.hpp"
#include <algorithm>
#include <cstring>

namespace development
{
    namespace
    {
        constexpr std::array<unsigned, 5> s_Table{ 2, 1, 0, 3, 4 };

        struct WeaponDefinition
        {
            blackout::Padding<12> BeforeLabel;
            std::uint32_t Label;
        };

        struct WeaponRecord
        {
            std::uint64_t ID;
            blackout::GPointer<void> Model;
            blackout::Padding<12> BeforeDefinition;
            blackout::GPointer<WeaponDefinition> Definition;
            blackout::Padding<4> Tail;
        };

        struct WeaponList
        {
            std::uint8_t Unknown, Count;
            blackout::Padding<2> Padding;
            blackout::GPointer<WeaponRecord> Records;
        };

        struct Inventory
        {
            static const blackout::GPointer<blackout::GPointer<Inventory>> Current;
            blackout::GPointer<WeaponList> Weapons;
        };

        inline constexpr blackout::GPointer<blackout::GPointer<Inventory>> Inventory::Current{ 0x2D12D0 };
        static_assert(sizeof(WeaponRecord) == 32 && offsetof(WeaponRecord, Definition) == 24);

        struct Labels
        {
            static constexpr blackout::GPointer<std::uint32_t> Health{ 0x2AB724 }, Ammunition{ 0x2AB6D4 }, Suppressors{ 0x2AB740 };
            static constexpr blackout::GFunction<blackout::GPointer<const char>(std::uint32_t)> ByHash{ 0x1F3A80 }, ByName{ 0x1F3AC0 };
        };

        std::string objective(std::uint64_t model)
        {
            switch (model)
            {
            case 0x5595594AA5229000ull:
                return "Blue documents";
            case 0x5595594A2AD8E600ull:
                return "Black documents";
            case 0x55955BA5E7CC0000ull:
                return "Red documents";
            case 0x55955B603B4E6600ull:
                return "Plans";
            case 0x5595596641019000ull:
                return "Briefcase";
            default:
                return {};
            }
        }
    }

    unsigned PickupHeader::count(unsigned kind) const
    {
        return kind < s_Table.size() ? Counts[s_Table[kind]] : 0;
    }

    unsigned PickupHeader::index(unsigned kind, unsigned variant) const
    {
        for (unsigned i = 0; i < s_Table[kind]; ++i) variant += Counts[i];
        return variant;
    }

    PickupData::PickupData(const blackout::ModAPI& api) :
        m_API(api),
        m_Manager(*PickupManager::Current)
    {
        if (m_Manager)
            api.readGuest(m_Manager.address() + offsetof(PickupManager, Header), &m_Header, sizeof(m_Header));
    }

    std::uint32_t PickupData::identity() const
    {
        return m_Header.address();
    }

    unsigned PickupData::count(unsigned kind) const
    {
        return m_Header ? m_Header->count(kind) : 0;
    }

    bool PickupData::available(unsigned kind, unsigned variant) const
    {
        if (variant >= count(kind) || !m_Manager->Models)
            return false;
        auto model = m_Manager->Models[m_Header->index(kind, variant)];
        if (!model)
            return false;
        std::uint32_t first{};
        if (!m_API.readGuest(model.address(), &first, sizeof(first)))
            return false;
        if (kind != 2)
            return true;
        auto inventory = *Inventory::Current;
        if (!m_Header->Weapons || !inventory || !inventory->Weapons)
            return false;
        const auto list = inventory->Weapons;
        if (!list->Count || list->Count > 127 || !list->Records)
            return false;
        const auto weapon = m_Header->Weapons[variant].Weapon;
        for (unsigned i = 0; i < list->Count; ++i)
        {
            const auto& item = list->Records[i];
            if (item.ID == weapon && item.Model)
                return true;
        }
        return false;
    }

    std::string PickupData::name(unsigned kind, unsigned variant) const
    {
        if (kind == 3 && m_Header->Objectives)
            return objective(m_Header->Objectives[variant]);
        auto resources = (*GameResources::Current).address();
        if (!resources)
            return {};
        std::uint32_t key{};
        if (kind == 0 && variant < 2)
            key = Labels::Health[variant];
        if (kind == 1 && variant < 10)
            key = Labels::Ammunition[variant];
        if (kind == 4 && variant < 18)
            key = Labels::Suppressors[variant];
        if (kind == 2)
        {
            auto inventory = *Inventory::Current;
            auto weapon = m_Header->Weapons[variant].Index;
            if (!inventory || !inventory->Weapons || weapon >= inventory->Weapons->Count || !inventory->Weapons->Records)
                return {};
            const auto def = inventory->Weapons->Records[weapon].Definition;
            if (def)
                key = def->Label;
        }
        if (!key)
            return {};
        const auto text = kind == 2 ? Labels::ByHash.withRegisters({ { blackout::GuestRegister::ECX, resources } }, key) : Labels::ByName.withRegisters({ { blackout::GuestRegister::ECX, key } }, resources);
        if (!text)
            return {};
        return std::string(text.resolve(), strnlen(text.resolve(), 256));
    }
}
