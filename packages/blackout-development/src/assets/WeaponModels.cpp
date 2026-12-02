#include "WeaponModels.hpp"
#include "debug/PickupData.hpp"
#include <algorithm>
#include <blackout/ServiceRef.hpp>
#include <cstdio>
#include <cstring>
#include <utility>

namespace development
{
    namespace
    {
        class ScopedDictionaries
        {
        public:
            explicit ScopedDictionaries(ResourceDictionaries& dictionaries) :
                m_Live(dictionaries),
                m_Stage(std::exchange(dictionaries, {}))
            {
            }

            ~ScopedDictionaries()
            {
                m_Live = m_Stage;
            }

        private:
            ResourceDictionaries& m_Live;
            ResourceDictionaries m_Stage;
        };
    }

    bool WeaponModels::retain(const blackout::ContiguousMemory& memory, GameResources& resources, std::span<const std::uint8_t> bytes)
    {
        if (!WeaponBundle::valid(bytes))
            return false;
        const auto base = memory.allocate(static_cast<std::uint32_t>(bytes.size()), 128);
        if (!base)
            return false;
        const blackout::GPointer<WeaponBundle> package(base);
        std::memcpy(package.resolve(), bytes.data(), bytes.size());
        {
            ScopedDictionaries isolated(resources.Dictionaries);
            try
            {
                WeaponBundle::Relocate.withRegisters({ { blackout::GuestRegister::EAX, base } });
            }
            catch (const std::runtime_error&)
            {
                memory.free(base);
                return false;
            }
        }
        // Spawned pickups and their materials keep guest pointers across level
        // changes. The physical allocation lives until the guest shuts down.
        const auto dictionary = package->Geometry;
        for (std::uint32_t i = 0; i < dictionary->Count; ++i)
        {
            const auto& entry = dictionary->Entries[i];
            m_Models.try_emplace(entry.id(), entry.Model);
        }
        return true;
    }

    bool WeaponModels::load(const blackout::ModAPI& api)
    {
        const auto resources = *GameResources::Current;
        ResourceDictionaries slots;
        if (!resources || !api.readGuest(resources.address() + offsetof(GameResources, Dictionaries), &slots, sizeof(slots)))
            return false;
        blackout::ServiceRef<blackout::DiscReader> disc(api, blackout::DiscReaderService);
        blackout::ServiceRef<blackout::ContiguousMemory> memory(api, blackout::ContiguousMemoryService);
        if (!disc || !memory || std::ranges::find(slots.Textures, nullptr) == slots.Textures.end() || std::ranges::find(slots.Geometry, nullptr) == slots.Geometry.end())
            return false;

        struct LoadContext
        {
            WeaponModels& Models;
            const blackout::ContiguousMemory& Memory;
            GameResources& Resources;
        } context{ *this, *memory, *resources };

        for (unsigned level : { 0u, 3u, 4u, 6u })
        {
            char path[80];
            std::snprintf(path, sizeof(path), "levels\\level_%02u\\stg_0001\\guns.bin", level);
            const bool retained = disc->visit(path, 4u * 1024 * 1024, &context, [](void* value, const std::uint8_t* data, std::uint32_t size)
            {
                auto& ctx = *static_cast<LoadContext*>(value);
                return ctx.Models.retain(ctx.Memory, ctx.Resources, { data, size });
            });
            api.log(((retained ? std::string("debug weapons: retained ") : std::string("debug weapons: unavailable ")) + path).c_str());
        }
        return true;
    }

    void WeaponModels::supply(const blackout::ModAPI& api)
    {
        const auto manager = *PickupManager::Current;
        blackout::GPointer<PickupHeader> header;
        blackout::GPointer<blackout::GPointer<void>> models;
        PickupHeader description;
        if (!manager || !api.readGuest(manager.address() + offsetof(PickupManager, Header), &header, sizeof(header)) || !header ||
            !api.readGuest(header.address(), &description, sizeof(description)) || !description.Weapons ||
            !api.readGuest(manager.address() + offsetof(PickupManager, Models), &models, sizeof(models)) || !models)
            return;
        if (!m_Loaded)
            m_Loaded = load(api);
        if (m_Models.empty())
            return;
        std::array<WeaponPickup, UINT8_MAX> entries;
        std::array<blackout::GPointer<void>, UINT8_MAX> current;
        const auto count = description.Counts.front();
        if (!count || !api.readGuest(description.Weapons.address(), entries.data(), count * sizeof(entries[0])) || !api.readGuest(models.address(), current.data(), count * sizeof(current[0])))
            return;
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto found = m_Models.find(entries[i].Model);
            if (found == m_Models.end() || current[i] == found->second)
                continue;
            std::array<std::uint8_t, 16> modelHeader;
            if (!current[i] || !api.readGuest(current[i].address(), modelHeader.data(), modelHeader.size()))
                models[i] = found->second;
        }
    }
}
