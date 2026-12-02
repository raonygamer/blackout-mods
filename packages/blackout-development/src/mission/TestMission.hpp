#pragma once
#include <blackout/ModAPI.hpp>

namespace development
{
    class TestMission
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static void update();

    private:
        static const blackout::ModAPI* s_API;
        static std::uint8_t s_Level;
        static bool s_Started;
    };
}
