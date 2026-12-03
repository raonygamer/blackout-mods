#include <blackout/ModAPI.hpp>
#include <blackout/MovieFolder.hpp>

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory)
{
    return blackout::compatible(api) && blackout::MovieFolder::publish(*api, directory);
}
