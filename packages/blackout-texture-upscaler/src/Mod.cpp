#include "Cache.hpp"
#include "Generator.hpp"
#include "Page.hpp"
#include <blackout/ModAPI.hpp>
#include <blackout/ModData.hpp>
#include <blackout/ServiceRef.hpp>
#include <blackout/Textures.hpp>
#include <filesystem>
#include <memory>
#include <string>

namespace
{
    upscaler::Cache s_Cache;
    std::unique_ptr<upscaler::Generator> s_Generator;

    std::filesystem::path utf8Path(const std::string& text)
    {
        return reinterpret_cast<const char8_t*>(text.c_str());
    }

    // textures are drawn from the cache as it fills
    constexpr blackout::TextureFiles s_Files{ 0, [](const blackout::TextureInfo& texture, char* path, std::size_t size)
    {
        return s_Cache.path(texture.Key, path, size);
    }, []
    {
        return s_Cache.revision();
    }, []
    {
        return s_Cache.arrivals();
    } };
}

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* modDirectory)
{
    if (!blackout::compatible(api) || !modDirectory)
        return false;
    std::string data;
    blackout::ServiceRef<blackout::ModData> storage(*api, blackout::ModDataService);
    if (!storage || !storage->visit(*api, &data, [](void* out, const char* directory)
    {
        *static_cast<std::string*>(out) = directory;
    }))
        return false;
    if (!upscaler::Page::publish(*api, s_Cache) || !s_Files.publish(*api, "cache"))
        return false;
    s_Generator = std::make_unique<upscaler::Generator>(*api, s_Cache, utf8Path(modDirectory) / "assets" / "models", utf8Path(data) / "cache", upscaler::Page::options());
    upscaler::Page::attach(s_Generator.get());
    return true;
}

BLACKOUT_EXPORT void BlackoutUnload()
{
    upscaler::Page::attach(nullptr);
    s_Generator.reset();
}
