#include "Settings.hpp"
#include <atomic>
#include <blackout/MenuItem.hpp>
#include <blackout/OptionBranch.hpp>
#include <blackout/Preferences.hpp>
#include <blackout/ServiceRef.hpp>
#include <blackout/SettingAvailability.hpp>
#include <blackout/SettingDetails.hpp>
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
            Quality,
            Occlusion,
            Strength,
            Radius,
            Lightmaps,
            Count
        };

        struct Choice
        {
            const char* Key;
            const char* const* Names;
            int Values;
            int Default;
            std::atomic<int> Value{};
        };

        constexpr const char* s_Switch[]{ "OFF", "ON" };
        constexpr const char* s_Views[]{ "OFF", "GEOMETRY", "ALIGNMENT", "RTAO" };
        static_assert(std::size(s_Views) == static_cast<std::size_t>(DebugView::Mode::Count));
        constexpr const char* s_Qualities[]{ "LOW", "MEDIUM", "HIGH", "ULTRA" };
        static_assert(std::size(s_Qualities) == static_cast<std::size_t>(rt::Quality::Count));
        constexpr const char* s_Strengths[]{ "25%", "50%", "75%", "100%", "125%", "150%" };
        constexpr float s_StrengthValues[]{ 0.25f, 0.5f, 0.75f, 1.f, 1.25f, 1.5f };
        constexpr const char* s_Radii[]{ "0.5 M", "1 M", "1.5 M", "2 M", "3 M" };
        constexpr float s_RadiusValues[]{ 0.5f, 1.f, 1.5f, 2.f, 3.f };
        static_assert(std::size(s_Strengths) == std::size(s_StrengthValues) && std::size(s_Radii) == std::size(s_RadiusValues));
        // in the order of Control
        Choice s_Choices[Control::Count]{
            { "rt_enabled", s_Switch, 2, 0 },
            { "rt_debug_view", s_Views, std::size(s_Views), 0 },
            { "rt_quality", s_Qualities, std::size(s_Qualities), 1 },
            { "rt_ambient_occlusion", s_Switch, 2, 1 },
            { "rt_occlusion_strength", s_Strengths, std::size(s_Strengths), 3 },
            { "rt_occlusion_radius", s_Radii, std::size(s_Radii), 2 },
            { "rt_lightmaps", s_Switch, 2, 1 }
        };
        const blackout::ModAPI* s_API{};
        const Renderer* s_Renderer{};

        void store(Choice& choice, int value)
        {
            choice.Value = value;
            if (blackout::ServiceRef<blackout::Preferences> preferences(*s_API, blackout::PreferencesService); preferences)
                preferences->write({ choice.Key, blackout::PreferenceType::Integer, value });
        }

        // Without its lightmaps the level is lit by traced global illumination, occlusion and shadows alone,
        // so all three have to be on. Global illumination and shadows are not made yet.
        bool lightmapsReplaceable()
        {
            return false;
        }

        void value(int control, int step, char* text, std::size_t size)
        {
            if (control < 0 || control >= Control::Count)
                return;
            auto& choice = s_Choices[control];
            if (control == Control::Lightmaps && !lightmapsReplaceable())
            {
                std::snprintf(text, size, "%s", choice.Names[1]);
                return;
            }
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
                store(choice, choice.Default);
        }

        bool enabled(int control)
        {
            if (control == Control::Lightmaps)
                return lightmapsReplaceable();
            if (s_Renderer->support() == Support::Unavailable)
                return false;
            return control == Control::Enabled || s_Choices[Control::Enabled].Value;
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
            blackout::Preference saved[]{ { choice.Key, blackout::PreferenceType::Integer, choice.Default } };
            preferences->read(saved);
            choice.Value = saved[0].Value >= 0 && saved[0].Value < choice.Values ? static_cast<int>(saved[0].Value) : choice.Default;
        }
        static constexpr const char* s_Group = "RAY TRACING";
        static constexpr blackout::MenuItem s_Rows[]{
            { 0, 0, 1, s_Group, "blackout-rt/ray_tracing", blackout::ControlKind::Value, Control::Enabled, s_Provider },
            { 0, 0, 2, s_Group, "blackout-rt/quality", blackout::ControlKind::Value, Control::Quality, s_Provider },
            { 0, 0, 10, s_Group, "blackout-rt/ambient_occlusion", blackout::ControlKind::Value, Control::Occlusion, s_Provider },
            { 0, 0, 90, s_Group, "blackout-rt/debug_view", blackout::ControlKind::Value, Control::Debug, s_Provider }
        };
        static constexpr blackout::SharedOptions s_Category{ "ray-tracing", s_Group, 0, s_Rows, std::size(s_Rows) };
        // an effect is switched on its own row and tuned on the page that row opens
        static constexpr const char* s_Occlusion = "RTAO";
        static constexpr blackout::MenuItem s_OcclusionRows[]{
            { 0, 0, 0, s_Occlusion, "blackout-rt/occlusion_strength", blackout::ControlKind::Value, Control::Strength, s_Provider },
            { 0, 0, 1, s_Occlusion, "blackout-rt/occlusion_radius", blackout::ControlKind::Value, Control::Radius, s_Provider }
        };
        static constexpr blackout::SharedOptions s_OcclusionPage{ "ray-tracing.rtao", s_Occlusion, 0, s_OcclusionRows, std::size(s_OcclusionRows) };
        static constexpr blackout::SettingDetails s_Details{ [](int control) -> const char*
        {
            return control == Control::Occlusion ? "menu.shared.ray-tracing.rtao" : nullptr;
        } };
        static constexpr const char* s_GraphicsGroup = blackout::GraphicsCategory.Title;
        static constexpr blackout::MenuItem s_GraphicsRows[]{
            { 0, 1, 90, s_GraphicsGroup, "blackout-rt/lightmaps", blackout::ControlKind::Value, Control::Lightmaps, s_Provider }
        };
        static constexpr auto s_Graphics = blackout::GraphicsCategory.options(s_GraphicsRows, std::size(s_GraphicsRows));
        static constexpr blackout::OptionBranch s_Branch{ blackout::GraphicsCategory.Screen, "menu.shared.ray-tracing", "blackout-rt/ray_tracing", 100 };
        static constexpr blackout::SettingValues s_Values{ value, reset };
        static constexpr blackout::SettingAvailability s_Availability{ enabled };
        return api.publishService(s_Provider, &s_Values) && s_Availability.publish(api, s_Provider) && s_Category.publish(api, "blackout-rt") && s_OcclusionPage.publish(api, "blackout-rt") && s_Details.publish(api, s_Provider) && s_Graphics.publish(api, "blackout-rt") && s_Branch.publish(api);
    }

    RenderOptions Settings::options()
    {
        return { s_Choices[Control::Enabled].Value != 0,
                 static_cast<DebugView::Mode>(s_Choices[Control::Debug].Value.load()),
                 s_Choices[Control::Occlusion].Value != 0,
                 static_cast<rt::Quality>(s_Choices[Control::Quality].Value.load()),
                 s_RadiusValues[s_Choices[Control::Radius].Value],
                 s_StrengthValues[s_Choices[Control::Strength].Value] };
    }
}
