#pragma once
#include <atomic>
#include <blackout/ModAPI.hpp>

namespace development
{
    class MissionSelection
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static void update(bool gameplay);
        static void clear();
        static bool available();
        static bool restart(); // the mission being played

    private:
        // One atomic state serializes the render-thread request with guest-thread transitions.
        static constexpr int s_Unavailable = -2, s_Idle = -1;
        static std::atomic<int> s_Request;
        static bool request(std::uint32_t choice);
    };
}
