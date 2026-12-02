#include "playback/SubtitlePlayback.hpp"
#include "renderer/CaptionRenderer.hpp"
#include "settings/Settings.hpp"
#include <blackout/LocalizationAssets.hpp>

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory)
{
    if (!api || api->Size < sizeof(*api) || api->Version != blackout::APIVersion)
        return false;
    return blackout::LocalizationAssets::publish(*api, "assets/translations/menu.json") &&
           subtitles::Settings::publish(*api) && subtitles::SubtitlePlayback::instance().publish(*api, directory) &&
           subtitles::CaptionRenderer::publish(*api);
}

BLACKOUT_EXPORT void BlackoutUnload()
{
    subtitles::SubtitlePlayback::instance().release();
}

BLACKOUT_EXPORT void BlackoutEvent(const blackout::EventInfo* event)
{
    if (event && (event->Type == blackout::Event::ModEnabled || event->Type == blackout::Event::ModDisabled))
        subtitles::SubtitlePlayback::instance().invalidate();
}
