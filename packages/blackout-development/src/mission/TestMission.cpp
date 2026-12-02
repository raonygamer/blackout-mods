#include "TestMission.hpp"
#include "MissionFrontend.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace development
{
    const blackout::ModAPI* TestMission::s_API;
    std::uint8_t TestMission::s_Level;
    bool TestMission::s_Started;

    bool TestMission::initialize(const blackout::ModAPI& api)
    {
        const char* test = std::getenv("BLACK_TEST_MISSION");
        if (!test || std::strcmp(test, "1"))
            return true;
        if (!blackout::bindGuestMemory(api))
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

    void TestMission::update()
    {
        if (!s_API)
            return;
        auto game = *retail::Game::Current;
        if (!game || !game->inFrontend())
            return;
        game->Frontend.requestSkip();
        if (s_Started)
            return;
        auto menu = *MissionFrontend::Current;
        if (!menu || !menu->canStart())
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
