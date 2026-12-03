cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(blackout-texture-upscaler LANGUAGES C CXX)
    set(BLACKOUT_RUNTIME_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../blackout-runtime" CACHE PATH "Blackout Runtime SDK source directory")
    include("${BLACKOUT_RUNTIME_SOURCE}/cmake/BlackoutSDK.cmake")
endif()
include(cmake/Engine.cmake)

blackout_add_package(blackout-texture-upscaler
    src/Mod.cpp
    src/Cache.cpp
    src/DDSFile.cpp
    src/Engine.cpp
    src/Generator.cpp
    src/ImageOps.cpp
    src/Page.cpp
    ASSET_ROOT "${upscaler_assets}"
    ASSETS ${upscaler_asset_files}
    FILES LICENSE
)
target_include_directories(blackout-texture-upscaler-module PRIVATE "${BLACKOUT_RUNTIME_SOURCE}/include")
target_link_libraries(blackout-texture-upscaler-module PRIVATE upscaler-engine)
upscaler_delay_vulkan(blackout-texture-upscaler-module)
