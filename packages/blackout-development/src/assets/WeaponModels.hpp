#pragma once
#include "WeaponBundle.hpp"
#include <blackout/ContiguousMemory.hpp>
#include <blackout/DiscReader.hpp>
#include <map>

namespace development
{
    class WeaponModels
    {
    public:
        void supply(const blackout::ModAPI& api);

    private:
        bool m_Loaded{};
        std::map<std::uint64_t, blackout::GPointer<void>> m_Models;
        bool load(const blackout::ModAPI& api);
        bool retain(const blackout::ContiguousMemory& memory, GameResources& resources, std::span<const std::uint8_t> bytes);
    };
}
