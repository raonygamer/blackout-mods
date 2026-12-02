cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(blackout-enhanced-fmvs LANGUAGES CXX)
    set(BLACKOUT_RUNTIME_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../blackout-runtime" CACHE PATH "Blackout Runtime SDK source directory")
    include("${BLACKOUT_RUNTIME_SOURCE}/cmake/BlackoutSDK.cmake")
endif()
file(GLOB movies CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "assets/videos/*.mp4")
blackout_add_package(blackout-enhanced-fmvs src/Mod.cpp FILES LICENSE assets/videos/FMV_NOTICE.md ${movies})

add_custom_target(check-enhanced-fmvs
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_movies.py" ${movies}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
add_dependencies(blackout-enhanced-fmvs-module check-enhanced-fmvs)
