#include "Settings.hpp"
#include <atomic>
#include <blackout/MenuItem.hpp>
#include <blackout/OptionBranch.hpp>
#include <blackout/Preferences.hpp>
#include <blackout/ServiceRef.hpp>
#include <blackout/SettingAvailability.hpp>
#include <blackout/SettingValues.hpp>
#include <blackout/SharedOptions.hpp>
#include <cstdio>
#include <iterator>

namespace rt
{
    namespace
    {
        constexpr char s_Provider[] = "blackout-rt.settings";

        enum Control
        {
            Enabled,
            Debug,
            Count
        };

        struct Choice
        {
            const char* Key;
            const char* const* Names;
            int Values;
            std::atomic<int> Value{};
        };

        constexpr const char* s_Switch[]{ "OFF", "ON" };
        constexpr const char* s_Views[]{ "OFF", "GEOMETRY", "ALIGNMENT" };
        static_assert(std::size(s_Views) == static_cast<std::size_t>(DebugView::Mode::Count));
        Choice s_Choices[Control::Count]{ { "rt_enabled", s_Switch, 2 }, { "rt_debug_view", s_Views, std::size(s_Views) } };
        const blackout::ModAPI* s_API{};
        const Renderer* s_Renderer{};

        void store(Choice& choice, int value)
        {
            choice.Value = value;
            if (blackout::ServiceRef<blackout::Preferences> preferences(*s_API, blackout::PreferencesService); preferences)
                preferences->write({ choice.Key, blackout::PreferenceType::Integer, value });
        }

        void value(int control, int step, char* text, std::size_t size)
        {
            if (control < 0 || control >= Control::Count)
                return;
            auto& choice = s_Choices[control];
            if (s_Renderer->support() == Support::Unavailable)
            {
                std::snprintf(text, size, "%s", "UNSUPPORTED");
                return;
            }
            if (step)
                store(choice, ((choice.Value + step) % choice.Values + choice.Values) % choice.Values);
            std::snprintf(text, size, "%s", choice.Names[choice.Value]);
        }

        void reset()
        {
            for (auto& choice : s_Choices)
                store(choice, 0);
        }

        bool enabled(int control)
        {
            return s_Renderer->support() != Support::Unavailable && (control == Control::Enabled || s_Choices[Control::Enabled].Value);
        }
    }

    bool Settings::publish(const blackout::ModAPI& api, const Renderer& renderer)
    {
        blackout::ServiceRef<blackout::Preferences> preferences(api, blackout::PreferencesService);
        if (!preferences)
            return false;
        s_API = &api;
        s_Renderer = &renderer;
        for (auto& choice : s_Choices)
        {
            blackout::Preference saved[]{ { choice.Key, blackout::PreferenceType::Integer, 0 } };
            preferences->read(saved);
            choice.Value = saved[0].Value >= 0 && saved[0].Value < choice.Values ? static_cast<int>(saved[0].Value) : 0;
        }
        static constexpr const char* s_Group = "RAY TRACING";
        static constexpr blackout::MenuItem s_Rows[]{
            { 0, 0, 1, s_Group, "blackout-rt/ray_tracing", blackout::ControlKind::Value, Control::Enabled, s_Provider },
            { 0, 0, 90, s_Group, "blackout-rt/debug_view", blackout::ControlKind::Value, Control::Debug, s_Provider }
        };
        static constexpr blackout::SharedOptions s_Category{ "ray-tracing", s_Group, 0, s_Rows, std::size(s_Rows) };
        static constexpr auto s_Graphics = blackout::GraphicsCategory.options();
        static constexpr blackout::OptionBranch s_Branch{ blackout::GraphicsCategory.Screen, "menu.shared.ray-tracing", "blackout-rt/ray_tracing", 100 };
        static constexpr blackout::SettingValues s_Values{ value, reset };
        static constexpr blackout::SettingAvailability s_Availability{ enabled };
        return api.publishService(s_Provider, &s_Values) && s_Availability.publish(api, s_Provider) && s_Category.publish(api, "blackout-rt") && s_Graphics.publish(api, "blackout-rt") && s_Branch.publish(api);
    }

    RenderOptions Settings::options()
    {
        return { s_Choices[Control::Enabled].Value != 0, static_cast<DebugView::Mode>(s_Choices[Control::Debug].Value.load()) };
    }
}
