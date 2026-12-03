cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(blackout-development LANGUAGES CXX)
    set(BLACKOUT_RUNTIME_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../blackout-runtime" CACHE PATH "Blackout Runtime SDK source directory")
    include("${BLACKOUT_RUNTIME_SOURCE}/cmake/BlackoutSDK.cmake")
endif()
option(BLACK_ENABLE_DEBUG_TOOLS "Include the development panel, level selection and debug controls" ON)

blackout_add_package(blackout-development
    src/Mod.cpp
    FILES LICENSE
)
if(BLACK_ENABLE_DEBUG_TOOLS)
    target_sources(blackout-development-module PRIVATE src/diagnostics/FrameCapture.cpp src/diagnostics/FrameImage.cpp src/diagnostics/FrameReport.cpp src/diagnostics/ThreadReport.cpp src/panel/DevMenu.cpp src/panel/MenuSheet.cpp src/panel/EnemyPages.cpp src/enemies/EnemyDirector.cpp src/enemies/SpawnTemplates.cpp src/player/PlayerTools.cpp src/game/Placement.cpp src/arena/ChessboardSkin.cpp src/arena/FlatArena.cpp src/arena/FloorCollision.cpp src/arena/FloorDrawing.cpp src/panel/AreaPanel.cpp src/panel/ActionList.cpp src/debug/PickupData.cpp src/debug/PickupCatalog.cpp src/debug/PickupSpawner.cpp src/debug/FreeCamera.cpp src/debug/ToolInput.cpp src/mission/MissionAreas.cpp src/mission/MissionSelection.cpp src/mission/TestMission.cpp src/assets/WeaponStream.cpp src/assets/WeaponBundle.cpp src/assets/WeaponModels.cpp)
    target_compile_definitions(blackout-development-module PRIVATE BLACK_ENABLE_DEBUG_TOOLS=1)
endif()
