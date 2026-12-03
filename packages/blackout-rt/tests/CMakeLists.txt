# Runs the ray tracing passes on synthetic geometry, without the game. See README.md beside this folder.
cmake_minimum_required(VERSION 3.25)
project(blackout-rt-test LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BLACKOUT_RUNTIME_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../../blackout-runtime" CACHE PATH "Blackout Runtime SDK source directory")
include("${CMAKE_CURRENT_SOURCE_DIR}/../cmake/Shaders.cmake")
set(source "${CMAKE_CURRENT_SOURCE_DIR}/../src")
add_executable(rt_test RenderTest.cpp
    "${source}/render/AccelerationStructures.cpp"
    "${source}/render/DebugView.cpp"
    "${source}/render/EffectPasses.cpp"
    "${source}/render/Renderer.cpp"
    "${source}/render/Resources.cpp"
    "${source}/render/SurfaceHistory.cpp"
    "${source}/render/Texture.cpp"
    "${source}/render/ViewConstants.cpp"
    "${source}/render/denoise/SVGF.cpp"
    "${source}/render/effects/AmbientOcclusion.cpp")
target_include_directories(rt_test PRIVATE "${source}" "${BLACKOUT_RUNTIME_SOURCE}/include")
target_compile_definitions(rt_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(rt_test PRIVATE d3d12 dxgi dxguid)
rt_add_shaders(rt_test)
