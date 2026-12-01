cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(blackout-graphics LANGUAGES CXX)
    set(BLACKOUT_RUNTIME_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../blackout-runtime" CACHE PATH "Blackout Runtime SDK source directory")
    include("${BLACKOUT_RUNTIME_SOURCE}/cmake/BlackoutSDK.cmake")
endif()

blackout_add_package(blackout-graphics
    src/Mod.cpp
    src/effects/ReloadBlur.cpp
    src/visibility/Visibility.cpp
    src/antialiasing/SMAA.cpp
    src/sampling/Sampling.cpp
    src/settings/SettingsMenu.cpp
    FILES LICENSE assets/translations/menu.json
)
