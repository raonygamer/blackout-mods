cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(blackout-rt LANGUAGES CXX)
    set(BLACKOUT_RUNTIME_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../blackout-runtime" CACHE PATH "Blackout Runtime SDK source directory")
    include("${BLACKOUT_RUNTIME_SOURCE}/cmake/BlackoutSDK.cmake")
endif()
include(cmake/Shaders.cmake)

blackout_add_package(blackout-rt
    src/Mod.cpp
    src/render/AccelerationStructures.cpp
    src/render/DebugView.cpp
    src/render/Renderer.cpp
    src/render/Resources.cpp
    src/render/ViewConstants.cpp
    src/scene/LevelScene.cpp
    src/scene/UnitMesh.cpp
    src/settings/Settings.cpp
    FILES LICENSE assets/translations/menu.json
)
target_include_directories(blackout-rt-module PRIVATE src)
target_link_libraries(blackout-rt-module PRIVATE d3d12 dxguid)
rt_add_shader(blackout-rt-module DebugView.hlsl vertex vs_6_5 DebugViewVertex)
rt_add_shader(blackout-rt-module DebugView.hlsl pixel ps_6_5 DebugViewPixel)
rt_add_shader(blackout-rt-module DebugView.hlsl pixelMultisampled ps_6_5 DebugViewPixelMultisampled)
