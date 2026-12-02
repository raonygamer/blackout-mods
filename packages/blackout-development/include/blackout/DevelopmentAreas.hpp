#pragma once
#include <cstdint>

namespace blackout
{
    enum class AreaAction : std::uint32_t
    {
        Load,
        Unload,
        Teleport,
        Travel
    };

    struct MissionArea
    {
        std::uint64_t Revision{};
        std::uint32_t Level{}, Count{}, Current{}, Inspected{};
        bool Resident{}, CanLoad{}, CanUnload{}, CanTeleport{}, CanTravel{};
    };

    struct DevelopmentAreas
    {
        MissionArea (*Inspect)(unsigned unit);
        bool (*Request)(AreaAction action, unsigned unit, std::uint64_t revision);

        MissionArea inspect(unsigned unit = 0) const
        {
            return Inspect(unit);
        }

        bool request(AreaAction action, unsigned unit, std::uint64_t revision) const
        {
            return Request(action, unit, revision);
        }
    };

    inline constexpr char DevelopmentAreasService[] = "development.areas.1";
}
