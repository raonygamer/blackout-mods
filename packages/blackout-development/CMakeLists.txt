blackout_add_package(blackout-development
    src/Mod.cpp
)
if(BLACK_ENABLE_DEBUG_TOOLS)
    target_include_directories(blackout-development-module PRIVATE "${BLACKOUT_PACKAGES_DIR}/blackout-ui/include")
    target_sources(blackout-development-module PRIVATE src/panel/ToolPanel.cpp src/panel/ActionList.cpp src/debug/PickupData.cpp src/debug/PickupCatalog.cpp src/debug/PickupSpawner.cpp src/debug/FreeCamera.cpp src/debug/ToolInput.cpp src/mission/MissionSelection.cpp src/mission/TestMission.cpp src/assets/WeaponStream.cpp src/assets/WeaponBundle.cpp src/assets/WeaponModels.cpp)
    target_compile_definitions(blackout-development-module PRIVATE BLACK_ENABLE_DEBUG_TOOLS=1)
endif()
