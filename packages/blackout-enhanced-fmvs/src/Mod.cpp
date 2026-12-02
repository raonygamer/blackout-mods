#include <blackout/Cinematics.hpp>
#include <blackout/ServiceRef.hpp>
#include <filesystem>

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory)
{
    if (!api || api->Version != blackout::APIVersion || api->Size < sizeof(*api) || !directory)
        return false;
    blackout::ServiceRef<blackout::Cinematics> cinematics(*api, blackout::CinematicsService);
    if (!cinematics)
        return false;

    const std::filesystem::path videos = std::filesystem::path(reinterpret_cast<const char8_t*>(directory)) / "assets/videos";
    std::error_code error;
    bool registered = false;
    for (std::filesystem::directory_iterator movie(videos, error), end; !error && movie != end; movie.increment(error))
    {
        const auto& path = movie->path();
        if (path.extension() != ".mp4")
            continue;
        const bool regular = movie->is_regular_file(error);
        if (error)
            break;
        if (!regular)
            continue;
        const auto original = u8"d:/videos/" + path.stem().u8string() + u8".xmv";
        const auto replacement = u8"assets/videos/" + path.filename().u8string();
        if (!cinematics->registerReplacement(*api, reinterpret_cast<const char*>(original.c_str()), reinterpret_cast<const char*>(replacement.c_str())))
        {
            api->log(reinterpret_cast<const char*>(replacement.c_str()));
            return false;
        }
        registered = true;
    }
    return registered && !error;
}
