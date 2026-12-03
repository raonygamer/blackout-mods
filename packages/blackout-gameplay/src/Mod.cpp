#include "ballistics/RealisticRounds.hpp"
#include "blackops/BlackOps.hpp"
#include "settings/Settings.hpp"
#include <blackout/ModAPI.hpp>

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory)
{
    if (!blackout::compatible(api))
        return false;
    return gameplay::BlackOps::publish(*api, directory) &&
           gameplay::Settings::publish(*api, "GAMEPLAY") &&
           gameplay::RealisticRounds::publish(*api);
}

BLACKOUT_EXPORT void BlackoutUnload()
{
    gameplay::BlackOps::release();
}
