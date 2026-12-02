#include "BlackOps.hpp"
#include "MissionSelection.hpp"
#include <blackout/Context.hpp>
#include <blackout/GFunction.hpp>
#include <blackout/OptionScreen.hpp>
#include <blackout/Preferences.hpp>
#include <fstream>

namespace gameplay
{
    BlackOps BlackOps::s_Instance;

    void BlackOps::startMission(X86Context& cpu, std::uint8_t* base)
    {
        auto game = *retail::Game::Current;
        blackout::GPointer<std::uint32_t> returnAddress(cpu.esp);
        if (*returnAddress == MissionSelection::AfterDifficultySelection && game &&
            game->Difficulty == MissionSelection::BlackOpsDifficulty && MissionSelection::available(*game))
        {
            if (static_cast<const blackout::NativeOptions*>(m_UI.Interface)->open("gameplay.blackops.screen.1"))
            {
                cpu.esp += sizeof(std::uint32_t);
                return;
            }
        }
        m_StartMission(&cpu, base);
    }

    void BlackOps::loadWeapon(X86Context& cpu, std::uint8_t* base)
    {
        blackout::GPointer<std::uint32_t> returnAddress(cpu.esp);
        if (*returnAddress == MissionSelection::AfterLoadoutSelection && !m_Rifle)
        {
            auto game = *retail::Game::Current;
            auto world = *retail::World::Current;
            if (game && world && game->Difficulty == MissionSelection::BlackOpsDifficulty)
                world->M16A2Enabled = 0;
        }
        m_LoadWeapon(&cpu, base);
    }

    void BlackOps::toggle()
    {
        m_Rifle = !m_Rifle;
        std::ofstream(m_Preference) << int(m_Rifle);
    }

    bool BlackOps::publish(const blackout::ModAPI& api, const char* directory)
    {
        if (!blackout::bindGuestMemory(api))
            return false;
        auto& self = s_Instance;
        self.m_API = &api;
        self.m_UI = api.acquireService(blackout::NativeOptionsService);
        if (!self.m_UI.Interface)
            return false;
        self.m_Preference = std::filesystem::u8path(directory) / "m16a2.txt";
        int enabled;
        if (std::ifstream(self.m_Preference) >> enabled)
            self.m_Rifle = enabled != 0;
        else if (auto lease = api.acquireService(blackout::PreferencesService); lease.Interface)
        {
            // Older installations kept this choice in black.toml before per-module persistence.
            blackout::Preference saved[] = { { "black_ops_m16a2", blackout::PreferenceType::Boolean, 1 } };
            static_cast<const blackout::Preferences*>(lease.Interface)->read(saved);
            self.m_Rifle = saved[0].Value != 0;
            api.releaseService(lease);
        }
        static constexpr blackout::OptionScreen s_Menu{
            "BLACK OPS", "Difficulty", "blackPoint", 2,
            [](size_t row) -> blackout::OptionRow
        {
            if (!row)
                return { "ENABLE M16A2", s_Instance.m_Rifle ? "ON" : "OFF" };
            return { "CONTINUE", "" };
        },
            [](size_t row, blackout::OptionAction input)
        {
            if (row == 0)
            {
                s_Instance.toggle();
                return true;
            }
            if (row == 1 && input == blackout::OptionAction::Confirm)
            {
                static constexpr blackout::GFunction<void(std::uint32_t)> s_Start{ MissionSelection::StartMission };
                s_Start(0);
                return true;
            }
            return false;
        }
        };
        return api.registerHook(MissionSelection::StartMission, [](X86Context* cpu, std::uint8_t* base)
        {
            s_Instance.startMission(*cpu, base);
        }, &self.m_StartMission) &&
               api.registerHook(MissionSelection::LoadWeapon, [](X86Context* cpu, std::uint8_t* base)
        {
            s_Instance.loadWeapon(*cpu, base);
        }, &self.m_LoadWeapon) &&
               api.publishService("gameplay.blackops.screen.1", &s_Menu);
    }

    void BlackOps::release()
    {
        if (s_Instance.m_UI.Token)
            s_Instance.m_API->releaseService(s_Instance.m_UI);
        s_Instance.m_UI = {};
    }

}
