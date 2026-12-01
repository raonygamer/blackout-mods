#include <blackout/Cinematics.hpp>
#include <blackout/ServiceRef.hpp>
#include <filesystem>
#include <fstream>
#include <json.hpp>

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory)
{
    if (!api || api->Version != blackout::APIVersion || api->Size < sizeof(*api) || !directory)
        return false;
    blackout::ServiceRef<blackout::Cinematics> cinematics(*api, blackout::CinematicsService);
    if (!cinematics)
        return false;
    std::ifstream input(std::filesystem::path(reinterpret_cast<const char8_t*>(directory)) / "assets" / "movies.json");
    const auto movies = nlohmann::json::parse(input, nullptr, false);
    if (!movies.is_object() || movies.empty())
        return false;
    for (const auto& [original, replacement] : movies.items())
    {
        if (!replacement.is_string() || !cinematics->registerReplacement(*api, original.c_str(), replacement.get_ref<const std::string&>().c_str()))
        {
            api->log(original.c_str());
            return false;
        }
    }
    return true;
}
