#include "Settings.hpp"
#include <blackout/OptionBranch.hpp>
#include <blackout/ValueScreen.hpp>

namespace subtitles
{
    bool Settings::publish(const blackout::ModAPI& api)
    {
        static constexpr blackout::MenuItem s_Subtitles[]{
            { 0, 4, 74, "SUBTITLES", "blackout-subtitles/show_subtitles", blackout::ControlKind::Value, Control::Enabled, Service },
            { 0, 4, 75, "SUBTITLES", "blackout-subtitles/subtitle_background", blackout::ControlKind::Value, Control::Background, Service },
            { 0, 4, 76, "SUBTITLES", "blackout-subtitles/text_size", blackout::ControlKind::Value, Control::Scale, Service },
            { 0, 4, 77, "SUBTITLES", "blackout-subtitles/emphasize_current_word", blackout::ControlKind::Value, Control::Emphasis, Service },
            { 0, 4, 78, "SUBTITLES", "blackout-subtitles/enemy_subtitles", blackout::ControlKind::Value, Control::Enemies, Service },
        };
        static constexpr blackout::OptionBranch s_Branch{ "menu.shared.interface", "subtitles.screen.1", "blackout-subtitles/subtitles", 4 };
        static constexpr blackout::SettingValues s_Values{ value, reset };
        return initialize(api) && api.publishService(Service, &s_Values) && blackout::ValueScreen<s_Subtitles>::publish(api, "subtitles.screen.1", s_Values) && s_Branch.publish(api);
    }
}
