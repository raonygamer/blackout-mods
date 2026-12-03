#pragma once
#include <blackout/ModSettings.hpp>

namespace gameplay
{
    enum SettingRow : std::size_t
    {
        RealisticSpeeds
    };

    // Options > MOD SETTINGS > GAMEPLAY
    inline constexpr blackout::ModSetting s_Settings[]{
        blackout::ModSetting::toggle("realistic_round_speeds", "REALISTIC ROUND SPEEDS"),
    };

    using Settings = blackout::ModSettingsPage<s_Settings>;
}
