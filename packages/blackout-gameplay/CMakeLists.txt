blackout_add_package(blackout-gameplay
    src/Mod.cpp
    src/blackops/BlackOps.cpp
)
target_include_directories(blackout-gameplay-module PRIVATE "${BLACKOUT_PACKAGES_DIR}/blackout-ui/include")
