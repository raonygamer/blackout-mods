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
        static void tickFilm(X86Context* cpu, std::uint8_t* base);
        static blackout::GuestFunction s_FilmTick;
        static const blackout::ModAPI* s_API;
        static std::uint8_t s_Level;
        static bool s_Started;
    };
}
