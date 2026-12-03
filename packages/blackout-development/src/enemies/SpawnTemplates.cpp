#include "SpawnTemplates.hpp"
#include <algorithm>
#include <blackout/GAllocator.hpp>
#include <blackout/GFunction.hpp>

namespace development
{
    namespace
    {
        std::uint32_t typeOf(const SpawnTemplate& value)
        {
            return value.Arguments[SpawnRecord::Type];
        }

        bool held(std::uint32_t record)
        {
            const auto manager = *AIManager::Current;
            if (!manager)
                return false;
            for (const auto& brain : manager->Brains)
                if (brain.InUse && brain.Body && brain.Body->SpawnRecord == record)
                    return true;
            return false;
        }

        bool current(const SpawnTemplate& value)
        {
            const auto game = *retail::Game::Current;
            const blackout::GPointer<SpawnRecord> record(value.Record);
            return game && game->Level == value.Level && record->ID == value.ID;
        }
    }

    void SpawnTemplates::remember(const SpawnTemplate& value)
    {
        const auto known = std::ranges::find(m_Templates, typeOf(value), typeOf);
        if (known != m_Templates.end())
            *known = value;
        else
            m_Templates.push_back(value);
        std::ranges::sort(m_Templates, {}, typeOf);
    }

    void SpawnTemplates::clear()
    {
        m_Templates.clear();
    }

    blackout::GPointer<SpawnRecord> SpawnTemplates::copy(blackout::GPointer<SpawnRecord> original)
    {
        for (std::size_t tried = 0; tried < s_Copies; ++tried)
        {
            auto& slot = m_Records[m_Next];
            m_Next = (m_Next + 1) % s_Copies;
            if (slot && held(slot.address()))
                continue;
            if (!slot)
                slot = blackout::GAllocator::allocate<SpawnRecord>(1);
            if (slot)
                *slot = *original;
            return slot;
        }
        return {};
    }

    std::uint32_t SpawnTemplates::spawn(std::uint32_t type, const std::array<float, 3>& position)
    {
        const auto found = std::ranges::find(m_Templates, type, typeOf);
        if (found == m_Templates.end() || !current(*found))
            return 0;
        if (!m_Counter)
            m_Counter = blackout::GAllocator::allocate<std::uint32_t>(1);
        if (!m_Counter)
            return 0;
        *m_Counter = 0;
        auto arguments = found->Arguments;
        // a counter and an identity of our own keep the level's scripts from counting or addressing the copy
        arguments[SpawnRecord::Counter] = m_Counter.address();
        arguments[SpawnRecord::IDLow] = ++m_Serial;
        arguments[SpawnRecord::IDHigh] = 0xDE7E10B0;

        // the level's record stays as it was: the copy has no orders, route or grenades
        const auto record = copy(blackout::GPointer<SpawnRecord>(found->Record));
        if (!record)
            return 0;
        record->Position = { position[0], position[1], position[2], record->Position[3] };
        record->ID = { arguments[SpawnRecord::IDLow], arguments[SpawnRecord::IDHigh] };
        record->Order = record->Route = record->Grenades = 0;
        const blackout::GFunction<std::uint32_t(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t)> command{ SpawnRecord::Command };
        return command.withRegisters({ { blackout::GuestRegister::ESI, record.address() } }, arguments[0], arguments[1], arguments[2], arguments[3], arguments[4], arguments[5], arguments[6], arguments[7], arguments[8], arguments[9], arguments[10]);
    }
}
