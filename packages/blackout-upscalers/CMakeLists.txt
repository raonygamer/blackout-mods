cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(blackout-upscalers LANGUAGES CXX)
    set(BLACKOUT_RUNTIME_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../blackout-runtime" CACHE PATH "Blackout Runtime SDK source directory")
    include("${BLACKOUT_RUNTIME_SOURCE}/cmake/BlackoutSDK.cmake")
endif()
include(cmake/FidelityFX.cmake)

blackout_add_package(blackout-upscalers
    src/Mod.cpp
    src/fsr/FrameGeneration.cpp
    src/fsr/Library.cpp
    src/fsr/Upscaling.cpp
    src/settings/Settings.cpp
    FILES LICENSE EXCEPTION.md assets/translations/menu.json
    ASSET_ROOT "${UPSCALERS_ASSETS}"
    ASSETS
        fidelityfx/amd_fidelityfx_loader_dx12.dll
        fidelityfx/amd_fidelityfx_upscaler_dx12.dll
        fidelityfx/amd_fidelityfx_framegeneration_dx12.dll
        fidelityfx/AMD-FidelityFX-license.md
)
target_include_directories(blackout-upscalers-module PRIVATE src)
target_include_directories(blackout-upscalers-module SYSTEM PRIVATE "${UPSCALERS_FFX}")
target_link_libraries(blackout-upscalers-module PRIVATE d3d12 dxguid)
target_compile_definitions(blackout-upscalers-module PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
