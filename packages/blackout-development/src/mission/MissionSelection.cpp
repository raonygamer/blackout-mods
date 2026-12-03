#include "MissionSelection.hpp"
#include "MissionFrontend.hpp"
#include <array>
#include <blackout/ToolAction.hpp>

namespace development
{
    namespace
    {
        constexpr std::array s_Names{ "Veblensk City Streets", "Treneska Border Crossing", "Naszran Town", "Naszran Foundry", "Tivliz Asylum", "Vratska Dockyard", "Graznei Bridge", "Spetriniv Gulag" };
        constexpr std::array<std::uint8_t, s_Names.size()> s_Levels{ 0, 1, 5, 3, 4, 6, 7, 8 };
    }

    std::atomic<int> MissionSelection::s_Request{ s_Unavailable };

    bool MissionSelection::available()
    {
        return s_Request.load() == s_Idle;
    }

    bool MissionSelection::request(std::uint32_t choice)
    {
        int idle = s_Idle;
        return choice < s_Levels.size() && s_Request.compare_exchange_strong(idle, s_Levels[choice]);
    }

    bool MissionSelection::restart()
    {
        const auto game = *retail::Game::Current;
        int idle = s_Idle;
        return game && s_Request.compare_exchange_strong(idle, int(game->Level));
    }

    void MissionSelection::clear()
    {
        s_Request.store(s_Unavailable);
    }

    void MissionSelection::update(bool gameplay)
    {
        auto menu = *MissionFrontend::Current;
        auto game = *retail::Game::Current;
        if (!gameplay || !menu || !menu->Ready || !game || game->inFrontend())
        {
            clear();
            return;
        }
        int state = s_Request.load();
        if (state == s_Unavailable)
        {
            s_Request.compare_exchange_strong(state, s_Idle);
            return;
        }
        if (state < 0 || !s_Request.compare_exchange_strong(state, s_Unavailable))
            return;
        game->Level = static_cast<std::uint8_t>(state);
        game->Stage = 1;
        game->Checkpoint = 1;
        MissionFrontend::RestartMission(0);
    }

    bool MissionSelection::initialize(const blackout::ModAPI& api)
    {
        static constexpr blackout::ToolAction s_Action{ "Mission", "Load mission from start", "Loading a mission discards the current unsaved run.", s_Names.data(), s_Names.size(), 1, available, request };
        clear();
        return blackout::bindGuestMemory(api) && api.publishService("development.tool.action.mission", &s_Action);
    }
}
