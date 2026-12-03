#include "arena/ChessboardSkin.hpp"
#include "arena/FlatArena.hpp"
#include "assets/WeaponStream.hpp"
#include "debug/FreeCamera.hpp"
#include "debug/PickupCatalog.hpp"
#include "debug/PickupSpawner.hpp"
#include "debug/ToolInput.hpp"
#include "diagnostics/FrameCapture.hpp"
#include "enemies/EnemyDirector.hpp"
#include "mission/MissionAreas.hpp"
#include "mission/MissionSelection.hpp"
#include "mission/TestMission.hpp"
#include "panel/DevMenu.hpp"
#include "player/PlayerTools.hpp"
#include <blackout/ModAPI.hpp>

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory)
{
    if (!blackout::compatible(api))
        return false;
#ifdef BLACK_ENABLE_DEBUG_TOOLS
    if (!development::MissionAreas::initialize(*api) || !development::MissionSelection::initialize(*api) || !development::TestMission::initialize(*api) || !development::WeaponStream::initialize(*api))
        return false;
    if (!development::PickupCatalog::initialize(*api) || !development::PickupSpawner::initialize(*api) || !development::FreeCamera::initialize(*api) || !development::ToolInput::publish(*api) || !development::FrameCapture::publish(*api) || !development::DevMenu::publish(*api))
        return false;
    if (!development::PlayerTools::initialize(*api) || !development::EnemyDirector::initialize(*api))
        return false;
    if (!development::FlatArena::initialize(*api))
        api->log("The flat arena is unavailable");
    // a Runtime without a texture service only loses the chessboard
    if (!development::ChessboardSkin::initialize(*api))
        api->log("Chessboard textures are unavailable");
#endif
    return true;
}

#ifdef BLACK_ENABLE_DEBUG_TOOLS
BLACKOUT_EXPORT void BlackoutUnload()
{
    development::DevMenu::release();
    development::ChessboardSkin::release();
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
        development::PlayerTools::update(event->Gameplay);
        development::EnemyDirector::update(event->Gameplay);
        development::FlatArena::update(event->Gameplay);
        if (!event->Gameplay)
            development::TestMission::update();
    }
    if (event->Type == blackout::Event::LevelLeft || event->Type == blackout::Event::BeforeDisable)
    {
        development::PickupCatalog::clear();
        development::FreeCamera::reset();
        development::MissionSelection::clear();
        development::MissionAreas::clear();
        development::PlayerTools::clear();
        development::EnemyDirector::clear();
        development::FlatArena::clear();
    }
}
#endif
