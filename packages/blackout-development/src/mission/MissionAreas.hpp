#pragma once
#include <array>
#include <blackout/DevelopmentAreas.hpp>
#include <blackout/ModAPI.hpp>
#include <cstdint>
#include <mutex>
#include <optional>

namespace development
{
    using blackout::AreaAction;

    struct AreaView
    {
        std::uint32_t World{};
        std::uint8_t Level{}, Count{}, Current{}, CurrentSlot{}, PlayerUnit{};
        std::array<int, 2> Resident{ -1, -1 };
        bool StreamAvailable{};
        bool operator==(const AreaView&) const = default;
        bool allows(AreaAction action, unsigned unit) const;
    };

    class MissionAreas
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static void update(bool gameplay);
        static void clear();
        static AreaView current(std::array<float, 3>& position);
        static bool request(AreaAction action, AreaView source, unsigned unit);

    private:
        struct Request
        {
            AreaAction Action;
            unsigned Unit;
        };

        static const blackout::ModAPI* s_API;
        static std::array<float, 3> s_PlayerPosition;
        static std::uint64_t s_Revision;
        static unsigned s_WarpedUnit;
        static blackout::MissionArea describe(unsigned unit);
        static bool submit(AreaAction action, unsigned unit, std::uint64_t revision);
        static AreaView inspect();
        static void stream(const AreaView& view, int unit);
        static void activate(X86Context* cpu, std::uint8_t* base);
        static void advance(X86Context* cpu, std::uint8_t* base);
        static bool restoreNext(std::uint32_t world);
        static std::mutex s_Mutex;
        static AreaView s_View;
        static std::optional<Request> s_Request;
        static blackout::GuestFunction s_Activate, s_Advance;
        static std::uint32_t s_OverrideWorld;
        static int s_DeferredAdvance;
    };
}
