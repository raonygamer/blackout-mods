cmake_minimum_required(VERSION 3.25)
project(BlackoutMods VERSION 2.17.0 LANGUAGES CXX)

set(BLACKOUT_RUNTIME_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/packages/blackout-runtime" CACHE PATH "Blackout Runtime SDK source directory")
include("${BLACKOUT_RUNTIME_SOURCE}/cmake/BlackoutSDK.cmake")
set(packages blackout-graphics blackout-gameplay blackout-development blackout-subtitles blackout-enhanced-fmvs blackout-texture-upscaler blackout-rt blackout-upscalers)
set(archives)
set(inputs)
foreach(package IN LISTS packages)
    add_subdirectory("packages/${package}")
    get_target_property(archive ${package} BLACKOUT_ARCHIVE)
    get_filename_component(filename "${archive}" NAME)
    list(APPEND archives "${filename}")
    list(APPEND inputs "${archive}")
endforeach()

set(bundle "${CMAKE_BINARY_DIR}/blackout-mods@${PROJECT_VERSION}.bpack")
add_custom_command(OUTPUT "${bundle}"
    COMMAND "${Python3_EXECUTABLE}" "${BLACKOUT_RUNTIME_SOURCE}/cmake/pack.py" "${bundle}" ${archives}
    DEPENDS ${inputs} "${BLACKOUT_RUNTIME_SOURCE}/cmake/pack.py" "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}" VERBATIM)
add_custom_target(blackout-mods ALL DEPENDS "${bundle}")
add_dependencies(blackout-mods ${packages})
install(FILES "${bundle}" DESTINATION .)
