#pragma once
#include "game/ActorLayout.hpp"
#include <vector>

namespace development
{
    // The level's own character spawn command.
    struct SpawnRecord
    {
        static constexpr std::uint32_t Command = 0x1B2640; // record in ESI, eleven arguments on the stack
        static constexpr std::size_t ArgumentCount = 11;
        static constexpr std::size_t Counter = 0, Type = 1, IDLow = 3, IDHigh = 4;
        blackout::Padding<0x10> BeforePosition;
        std::array<float, 4> Position;
        std::array<std::uint32_t, 2> ID;
        blackout::Padding<0x53 - 0x28> BeforeOrders;
        std::uint8_t Order, Route;
        blackout::Padding<0x5D - 0x55> BeforeGrenades;
        std::uint8_t Grenades;
        blackout::Padding<0x80 - 0x5E> Remaining; // past every field the game has been seen to read
    };

    static_assert(offsetof(SpawnRecord, Position) == 0x10 && offsetof(SpawnRecord, ID) == 0x20);
    static_assert(offsetof(SpawnRecord, Order) == 0x53 && offsetof(SpawnRecord, Route) == 0x54 && offsetof(SpawnRecord, Grenades) == 0x5D && sizeof(SpawnRecord) == 0x80);

    struct SpawnTemplate
    {
        std::array<std::uint32_t, SpawnRecord::ArgumentCount> Arguments;
        std::uint32_t Record;
        std::array<std::uint32_t, 2> ID;
        std::uint8_t Level;
    };

    // Remembers one spawn command of each character type the loaded level issued, to repeat it elsewhere.
    // The level's data stays where it is until the level is left. Game thread only.
    class SpawnTemplates
    {
    public:
        void remember(const SpawnTemplate& value);
        void clear();

        const std::vector<SpawnTemplate>& all() const
        {
            return m_Templates;
        }

        // the new character's brain, or null when the game has no room for it
        std::uint32_t spawn(std::uint32_t type, const std::array<float, 3>& position);

    private:
        // Each new character keeps its record, so copies are given out of a fixed set and reused only once no
        // living character holds them.
        static constexpr std::size_t s_Copies = 64;
        std::array<blackout::GPointer<SpawnRecord>, s_Copies> m_Records{};
        std::size_t m_Next{};
        blackout::GPointer<SpawnRecord> copy(blackout::GPointer<SpawnRecord> original);
        std::vector<SpawnTemplate> m_Templates;
        blackout::GPointer<std::uint32_t> m_Counter;
        std::uint32_t m_Serial{};
    };
}
