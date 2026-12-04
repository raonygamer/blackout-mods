#include "Settings.hpp"
#include <algorithm>
#include <blackout/MenuItem.hpp>
#include <blackout/Preferences.hpp>
#include <blackout/ServiceRef.hpp>
#include <blackout/SettingAvailability.hpp>
#include <blackout/SettingDetails.hpp>
#include <blackout/SettingValues.hpp>
#include <blackout/SharedOptions.hpp>
#include <cstdio>
#include <iterator>

namespace upscalers
{
    namespace
    {
        constexpr char s_Provider[] = "blackout-upscalers.settings";
        constexpr const char* s_Upscalers[]{ "OFF", "AUTO", "FSR 4", "FSR 3", "FSR 2" };
        constexpr int s_Majors[]{ 0, 0, 4, 3, 2 };
        // FSR's quality modes, after following the player's RENDER SCALE
        constexpr const char* s_Qualities[]{ "RENDER SCALE", "NATIVE AA", "QUALITY", "BALANCED", "PERFORMANCE", "ULTRA PERF." };
        constexpr float s_Ratios[]{ 0.f, 1.f, 1.f / 1.5f, 1.f / 1.7f, 1.f / 2.f, 1.f / 3.f };
        constexpr const char* s_Sharpness[]{ "OFF", "20%", "40%", "60%", "80%", "100%" };
        constexpr float s_SharpnessValues[]{ 0.f, 0.2f, 0.4f, 0.6f, 0.8f, 1.f };
        constexpr const char* s_Switch[]{ "OFF", "ON" };
        static_assert(std::size(s_Upscalers) == std::size(s_Majors) && std::size(s_Qualities) == std::size(s_Ratios) && std::size(s_Sharpness) == std::size(s_SharpnessValues));
        Settings* s_Settings{};
    }

    bool Settings::publish(const blackout::ModAPI& api, bool supported, bool generation)
    {
        blackout::ServiceRef<blackout::Preferences> preferences(api, blackout::PreferencesService);
        if (!preferences)
            return false;
        s_Settings = this;
        m_API = &api;
        m_Supported = supported;
        m_Generation = generation;
        for (auto& choice : m_Choices)
        {
            blackout::Preference saved[]{ { choice.Key, blackout::PreferenceType::Integer, choice.Default } };
            preferences->read(saved);
            choice.Value = saved[0].Value >= 0 && saved[0].Value < choice.Values ? static_cast<int>(saved[0].Value) : choice.Default;
        }
        static constexpr const char* s_Group = blackout::MonitorCategory.Title;
        // below RENDER SCALE
        static constexpr blackout::MenuItem s_Rows[]{
            { 0, 0, 5, s_Group, "blackout-upscalers/upscaler", blackout::ControlKind::Value, Control::Upscaler, s_Provider },
            { 0, 0, 6, s_Group, "blackout-upscalers/frame-generation", blackout::ControlKind::Value, Control::Generation, s_Provider }
        };
        static constexpr auto s_Monitor = blackout::MonitorCategory.options(s_Rows, std::size(s_Rows));
        // the upscaler is chosen on its own row and tuned on the page that row opens
        static constexpr const char* s_Details = "UPSCALER";
        static constexpr blackout::MenuItem s_DetailRows[]{
            { 0, 0, 0, s_Details, "blackout-upscalers/quality", blackout::ControlKind::Value, Control::Quality, s_Provider },
            { 0, 0, 1, s_Details, "blackout-upscalers/sharpness", blackout::ControlKind::Value, Control::Sharpness, s_Provider }
        };
        static constexpr blackout::SharedOptions s_Page{ "monitor.upscaler", s_Details, 0, s_DetailRows, std::size(s_DetailRows) };
        static constexpr blackout::SettingDetails s_Opens{ [](int control) -> const char*
        {
            return control == Control::Upscaler ? "menu.shared.monitor.upscaler" : nullptr;
        } };
        static constexpr blackout::SettingValues s_Values{ value, reset };
        static constexpr blackout::SettingAvailability s_Availability{ enabled };
        return api.publishService(s_Provider, &s_Values) && s_Availability.publish(api, s_Provider) && s_Monitor.publish(api, "blackout-upscalers") &&
               s_Page.publish(api, "blackout-upscalers") && s_Opens.publish(api, s_Provider);
    }

    bool Settings::active() const
    {
        return m_Supported && m_Choices[Control::Upscaler].Value != 0;
    }

    bool Settings::generates() const
    {
        return active() && m_Generation && m_Choices[Control::Generation].Value != 0;
    }

    float Settings::renderRatio() const
    {
        return active() ? s_Ratios[m_Choices[Control::Quality].Value] : 0.f;
    }

    float Settings::sharpness() const
    {
        return s_SharpnessValues[m_Choices[Control::Sharpness].Value];
    }

    std::uint64_t Settings::version() const
    {
        const int major = s_Majors[m_Choices[Control::Upscaler].Value];
        if (!major)
            return 0;
        std::lock_guard lock(m_Mutex);
        const auto found = std::ranges::find(m_Versions, major, &Version::Major);
        return found != m_Versions.end() ? found->ID : 0;
    }

    void Settings::offer(const std::vector<Version>& versions)
    {
        std::lock_guard lock(m_Mutex);
        m_Versions = versions;
    }

    bool Settings::offered(int value) const
    {
        std::lock_guard lock(m_Mutex);
        return !s_Majors[value] || m_Versions.empty() || std::ranges::find(m_Versions, s_Majors[value], &Version::Major) != m_Versions.end();
    }

    void Settings::store(Choice& choice, int value)
    {
        choice.Value = value;
        if (blackout::ServiceRef<blackout::Preferences> preferences(*m_API, blackout::PreferencesService); preferences)
            preferences->write({ choice.Key, blackout::PreferenceType::Integer, value });
    }

    void Settings::value(int control, int step, char* text, std::size_t size)
    {
        if (control < 0 || control >= Control::Count)
            return;
        auto& self = *s_Settings;
        auto& choice = self.m_Choices[control];
        if (!self.m_Supported || (control == Control::Generation && !self.m_Generation))
        {
            std::snprintf(text, size, "%s", "UNSUPPORTED");
            return;
        }
        if (step)
        {
            int next = choice.Value;
            do
                next = ((next + (step > 0 ? 1 : -1)) % choice.Values + choice.Values) % choice.Values;
            while (control == Control::Upscaler && !self.offered(next));
            self.store(choice, next);
        }
        static constexpr const char* const* s_Names[]{ s_Upscalers, s_Qualities, s_Sharpness, s_Switch };
        static_assert(std::size(s_Names) == Control::Count);
        const char* const* names = s_Names[control];
        std::snprintf(text, size, "%s", names[choice.Value]);
    }

    bool Settings::enabled(int control)
    {
        if (control == Control::Generation && !s_Settings->m_Generation)
            return false;
        return s_Settings->m_Supported && (control == Control::Upscaler || s_Settings->active());
    }

    void Settings::reset()
    {
        for (auto& choice : s_Settings->m_Choices)
            s_Settings->store(choice, choice.Default);
    }
}
