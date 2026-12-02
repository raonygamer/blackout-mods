#include "Settings.hpp"
#include "json.hpp"
#include <algorithm>
#include <blackout/JSONPreferences.hpp>
#include <blackout/Preferences.hpp>
#include <blackout/ServiceRef.hpp>
#include <cstdio>

namespace subtitles
{
    namespace
    {
        using JSON = nlohmann::json;
        using enum blackout::PreferenceType;
        constexpr blackout::Preference s_Defaults[]{ { "subtitles", Boolean, 1 }, { "subtitle_background", Boolean, 0 }, { "subtitle_scale", Integer, 100 }, { "subtitle_emphasis", Boolean, 1 }, { "subtitle_enemies", Boolean, 1 } };
        static_assert(std::size(s_Defaults) == Settings::Count);

        JSON encoded(int control, int value)
        {
            return control == Settings::Scale ? JSON(value) : JSON(value != 0);
        }

        bool save(const blackout::ModAPI& api, const JSON& values)
        {
            blackout::ServiceRef<blackout::JSONPreferences> storage(api, blackout::JSONPreferencesService);
            if (storage && storage->merge(api, values.dump()) == blackout::PreferenceResult::Success)
                return true;
            api.log("Could not save subtitle preferences");
            return false;
        }
    }

    const blackout::ModAPI* Settings::s_API{};
    std::array<std::atomic<int>, Settings::Count> Settings::s_Values{};

    bool Settings::initialize(const blackout::ModAPI& api)
    {
        s_API = &api;
        blackout::ServiceRef<blackout::JSONPreferences> storage(api, blackout::JSONPreferencesService);
        if (!storage)
            return false;
        JSON saved;
        const auto result = storage->read(api, "", &saved, [](void* target, const char* bytes, std::size_t size)
        {
            *static_cast<JSON*>(target) = JSON::parse(bytes, bytes + size, nullptr, false);
        });
        auto values = std::to_array(s_Defaults);
        if (result == blackout::PreferenceResult::Missing)
        {
            if (blackout::ServiceRef<blackout::Preferences> legacy(api, blackout::PreferencesService); legacy)
                legacy->read(values);
        }
        JSON initial = JSON::object();
        for (int i = 0; i < Count; ++i)
        {
            auto& pref = values[i];
            if (const auto it = saved.find(pref.Key); it != saved.end())
            {
                if (i == Scale && it->is_number_integer())
                    pref.Value = std::clamp(it->get<double>(), 80., 150.);
                else if (i != Scale && it->is_boolean())
                    pref.Value = it->get<bool>();
            }
            const int setting = i == Scale ? static_cast<int>(std::clamp<std::int64_t>(pref.Value, 80, 150)) : pref.Value != 0;
            s_Values[i] = setting;
            initial[pref.Key] = encoded(i, setting);
        }
        if (result == blackout::PreferenceResult::Missing)
            save(api, initial);
        return true;
    }

    void Settings::value(int control, int step, char* text, std::size_t size)
    {
        if (control < 0 || control >= Count || !text || !size)
            return;
        int setting = s_Values[control];
        if (step)
        {
            const int next = control == Scale ? 80 + 10 * (((setting - 80) / 10 + step % 8 + 8) % 8) : !setting;
            if (save(*s_API, JSON{ { s_Defaults[control].Key, encoded(control, next) } }))
                s_Values[control] = setting = next;
        }
        if (control == Scale)
            std::snprintf(text, size, "%d%%", setting);
        else
            std::snprintf(text, size, "%s", setting ? "ON" : "OFF");
    }

    void Settings::reset()
    {
        JSON values = JSON::object();
        for (int i = 0; i < Count; ++i) values[s_Defaults[i].Key] = encoded(i, static_cast<int>(s_Defaults[i].Value));
        if (save(*s_API, values))
            for (int i = 0; i < Count; ++i) s_Values[i] = static_cast<int>(s_Defaults[i].Value);
    }
}
