#include "blackops/BlackOps.hpp"
#include <blackout/ModAPI.hpp>

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory)
{
    if (!blackout::compatible(api))
        return false;
    return gameplay::BlackOps::publish(*api, directory);
}

BLACKOUT_EXPORT void BlackoutUnload()
{
    gameplay::BlackOps::release();
}
