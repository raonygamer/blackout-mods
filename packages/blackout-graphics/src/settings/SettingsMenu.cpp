#include "SettingsMenu.hpp"
#include "../antialiasing/SMAA.hpp"
#include "../effects/ReloadBlur.hpp"
#include "../sampling/Sampling.hpp"
#include "../visibility/Visibility.hpp"
#include <blackout/MenuItem.hpp>
#include <blackout/SharedOptions.hpp>

namespace graphics
{
    bool SettingsMenu::publish(const blackout::ModAPI& api)
    {
        static constexpr const char* s_Group = blackout::GraphicsCategory.Title;
        static constexpr blackout::MenuItem s_Items[]{
            { 0, 1, 47, s_Group, "blackout-graphics/msaa", blackout::ControlKind::Value, Sampling::Control::Samples, Sampling::ValuesService },
            { 0, 1, 48, s_Group, "blackout-graphics/smaa", blackout::ControlKind::Value, 0, SMAA::ValuesService },
            { 0, 1, 49, s_Group, "blackout-graphics/aa_ui", blackout::ControlKind::Value, Sampling::Control::Foreground, Sampling::ValuesService },
            { 0, 1, 50, s_Group, "blackout-graphics/anisotropic_filtering", blackout::ControlKind::Value, Sampling::Control::Filtering, Sampling::ValuesService },
            { 0, 1, 51, s_Group, "blackout-graphics/draw_distance", blackout::ControlKind::Value, 0, Visibility::ValuesService },
            { 0, 1, 52, s_Group, "blackout-graphics/reload_blur", blackout::ControlKind::Value, 0, ReloadBlur::ValuesService },
        };

        static constexpr auto s_Category = blackout::GraphicsCategory.options(s_Items, std::size(s_Items));
        return s_Category.publish(api, "blackout-graphics") && Visibility::publish(api) && ReloadBlur::publish(api) && SMAA::publish(api) && Sampling::publish(api);
    }
}
