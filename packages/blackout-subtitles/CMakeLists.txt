cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(blackout-subtitles LANGUAGES CXX)
    set(BLACKOUT_RUNTIME_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../blackout-runtime" CACHE PATH "Blackout Runtime SDK source directory")
    include("${BLACKOUT_RUNTIME_SOURCE}/cmake/BlackoutSDK.cmake")
endif()

blackout_add_package(blackout-subtitles
    src/Mod.cpp
    src/playback/SubtitleLibrary.cpp
    src/playback/SubtitlePlayback.cpp
    src/renderer/CaptionRenderer.cpp
    src/settings/Settings.cpp
    src/settings/SettingsMenu.cpp
    FILES LICENSE assets/subtitles.en_US.json assets/translations/menu.json
)

include("${BLACKOUT_RUNTIME_SOURCE}/cmake/JSON.cmake")
target_include_directories(blackout-subtitles-module PRIVATE "${tomlplusplus_SOURCE_DIR}/vendor")
