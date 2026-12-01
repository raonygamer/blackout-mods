#include "TestMission.hpp"
#include "MissionFrontend.hpp"
#include <blackout/Context.hpp>
#include <blackout/RetailFilmDefinition.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace development
{
    blackout::GuestFunction TestMission::s_FilmTick;
    const blackout::ModAPI* TestMission::s_API;
    std::uint8_t TestMission::s_Level;
    bool TestMission::s_Started;

    bool TestMission::initialize(const blackout::ModAPI& api)
    {
        const char* test = std::getenv("BLACK_TEST_MISSION");
        if (!test || std::strcmp(test, "1"))
            return true;
        constexpr std::uint32_t filmTick = 0x209DC0;
        if (!blackout::bindGuestMemory(api) || !api.registerHook(filmTick, tickFilm, &s_FilmTick))
            return false;
        if (const char* level = std::getenv("BLACK_TEST_LEVEL"))
        {
            if (level[0] >= '0' && level[0] <= '8' && level[0] != '2' && !level[1])
                s_Level = static_cast<std::uint8_t>(level[0] - '0');
            else
                api.log("test mission: invalid BLACK_TEST_LEVEL; using level 0");
        }
        s_API = &api;
        api.log("test mission: waiting for the front end to initialize");
        return true;
    }

    void TestMission::tickFilm(X86Context* cpu, std::uint8_t* base)
    {
        // At the frontend call site EBP is the frontend and EAX its embedded player.
        constexpr std::uint32_t afterFrontendFilmTick = 0x20F0E6;
        if (*blackout::GPointer<std::uint32_t>(cpu->esp) == afterFrontendFilmTick)
        {
            auto& scene = *blackout::GPointer<retail::FilmFrontend>(cpu->ebp);
            const bool background = retail::FilmDefinition::background(retail::FilmDefinition::Table.resolve(), scene.FilmIndex);
            if (!background && scene.Player.State >= 2 && scene.Player.State <= scene.Player.Playing)
                scene.Player.StopRequested = 1;
        }
        s_FilmTick(cpu, base);
    }

    void TestMission::update()
    {
        if (!s_API || s_Started)
            return;
        auto game = *retail::Game::Current;
        auto menu = *MissionFrontend::Current;
        if (!game || !menu || !game->inFrontend() || !menu->canStart())
            return;
        if (!*ControllerManager::InputMap)
        {
            auto devices = *ControllerManager::Current;
            if (!devices || !devices->First.Connected)
                return;
            struct ButtonPulse
            {
                std::uint16_t& Buttons;
                std::uint16_t Saved;
                ~ButtonPulse()
                {
                    Buttons = Saved;
                }
            } pulse{ devices->First.Pressed, devices->First.Pressed };
            pulse.Buttons = 0x10;
            ControllerManager::BindStart();
            return;
        }
        s_Started = true;
        char message[64];
        std::snprintf(message, sizeof(message), "test mission: starting level %u, stage 1", unsigned(s_Level));
        s_API->log(message);
        if (s_Level == 0)
            MissionFrontend::StartNewMission(0);
        else
        {
            game->Level = s_Level;
            game->Stage = 1;
            game->Checkpoint = 1;
            MissionFrontend::StartSelectedMission(0);
        }
    }
}
