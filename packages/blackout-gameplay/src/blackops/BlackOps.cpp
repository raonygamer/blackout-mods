#include "BlackOps.hpp"
#include "MissionSelection.hpp"
#include <blackout/Context.hpp>
#include <blackout/GFunction.hpp>
#include <blackout/JSONPreferences.hpp>
#include <blackout/OptionScreen.hpp>
#include <blackout/Preferences.hpp>
#include <blackout/ServiceRef.hpp>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace gameplay
{
    BlackOps BlackOps::s_Instance;

    void BlackOps::startMission(X86Context& cpu, std::uint8_t* base)
    {
        auto game = *retail::Game::Current;
        blackout::GPointer<std::uint32_t> returnAddress(cpu.esp);
        if (*returnAddress == MissionSelection::AfterDifficultySelection && game &&
            MissionSelection::available(*game))
        {
            if (static_cast<const blackout::NativeOptions*>(m_UI.Interface)->open("gameplay.blackops.screen.1", Continue))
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
            auto world = *retail::World::Current;
            if (world)
                world->M16A2Enabled = 0;
        }
        m_LoadWeapon(&cpu, base);
    }

    void BlackOps::toggle()
    {
        if (savePreference(!m_Rifle))
            m_Rifle = !m_Rifle;
    }

    bool BlackOps::savePreference(bool enabled) const
    {
        blackout::ServiceRef<blackout::JSONPreferences> storage(*m_API, blackout::JSONPreferencesService);
        if (storage && storage->merge(*m_API, enabled ? R"({"m16a2":true})" : R"({"m16a2":false})") == blackout::PreferenceResult::Success)
            return true;
        m_API->log("Could not save the M16A2 preference");
        return false;
    }

    void BlackOps::readPreference(const char* directory)
    {
        blackout::ServiceRef<blackout::JSONPreferences> storage(*m_API, blackout::JSONPreferencesService);
        m_Rifle = true;
        if (!storage)
            return;
        const auto result = storage->read(*m_API, "/m16a2", &m_Rifle, [](void* target, const char* bytes, std::size_t length)
        {
            const std::string_view value(bytes, length);
            if (value == "true" || value == "false")
                *static_cast<bool*>(target) = value == "true";
        });
        if (result != blackout::PreferenceResult::Missing)
            return;
        int enabled;
        if (std::ifstream(std::filesystem::u8path(directory) / "m16a2.txt") >> enabled)
            m_Rifle = enabled != 0;
        else if (blackout::ServiceRef<blackout::Preferences> legacy(*m_API, blackout::PreferencesService); legacy)
        {
            blackout::Preference saved[]{ { "black_ops_m16a2", blackout::PreferenceType::Boolean, 1 } };
            legacy->read(saved);
            m_Rifle = saved[0].Value != 0;
        }
        savePreference(m_Rifle);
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
        self.readPreference(directory);
        static constexpr blackout::OptionScreen s_Menu{
            "MISSION LOADOUT", "Difficulty", nullptr, RowCount,
            [](size_t row) -> blackout::OptionRow
        {
            if (row == Continue)
                return { "CONTINUE", "" };
            return { "ENABLE M16A2", s_Instance.m_Rifle ? "ON" : "OFF" };
        },
            [](size_t row, blackout::OptionAction input)
        {
            if (row == Rifle)
            {
                s_Instance.toggle();
                return true;
            }
            if (row == Continue && input == blackout::OptionAction::Confirm)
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
