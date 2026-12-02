#include "assets/WeaponStream.hpp"
#include "debug/FreeCamera.hpp"
#include "debug/PickupCatalog.hpp"
#include "debug/PickupSpawner.hpp"
#include "debug/ToolInput.hpp"
#include "diagnostics/FrameCapture.hpp"
#include "mission/MissionAreas.hpp"
#include "mission/MissionSelection.hpp"
#include "mission/TestMission.hpp"
#include "panel/ToolPanel.hpp"
#include <blackout/ModAPI.hpp>

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory)
{
    if (!api || api->Version != blackout::APIVersion || api->Size < sizeof(*api))
        return false;
#ifdef BLACK_ENABLE_DEBUG_TOOLS
    if (!development::MissionAreas::initialize(*api) || !development::MissionSelection::initialize(*api) || !development::TestMission::initialize(*api) || !development::WeaponStream::initialize(*api))
        return false;
    if (!development::PickupCatalog::initialize(*api) || !development::PickupSpawner::initialize(*api) || !development::FreeCamera::initialize(*api) || !development::ToolInput::publish(*api) || !development::FrameCapture::publish(*api) || !development::ToolPanel::publish(*api))
        return false;
#endif
    return true;
}

#ifdef BLACK_ENABLE_DEBUG_TOOLS
BLACKOUT_EXPORT void BlackoutUnload()
{
    development::ToolPanel::release();
}

BLACKOUT_EXPORT void BlackoutEvent(const blackout::EventInfo* event)
{
    if (!event)
        return;
    if (event->Type == blackout::Event::Frame)
    {
        development::FreeCamera::update(event->Gameplay, event->Focused);
        if (event->Gameplay)
            development::PickupCatalog::update();
        development::MissionAreas::update(event->Gameplay);
        development::MissionSelection::update(event->Gameplay);
        if (!event->Gameplay)
            development::TestMission::update();
    }
    if (event->Type == blackout::Event::LevelLeft || event->Type == blackout::Event::BeforeDisable)
    {
        development::PickupCatalog::clear();
        development::FreeCamera::reset();
        development::MissionSelection::clear();
        development::MissionAreas::clear();
    }
}
#endif
