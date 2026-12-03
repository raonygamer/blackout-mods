#include <blackout/ModAPI.hpp>
#include <blackout/ModSettingsMenu.hpp>
#include <blackout/ServiceRef.hpp>

namespace
{
    // the mod's tab under Options > MOD SETTINGS; it has no settings yet
    constexpr blackout::SharedOptions s_Tab{ "texture-upscaler", "TEXTURE UPSCALER", 0, nullptr, 0 };
}

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char*)
{
    if (!blackout::compatible(api))
        return false;
    blackout::ServiceRef<blackout::ModSettingsMenu> menu(*api, blackout::ModSettingsMenuService);
    return menu && menu->addTab(*api, s_Tab);
}

BLACKOUT_EXPORT void BlackoutUnload() {}
