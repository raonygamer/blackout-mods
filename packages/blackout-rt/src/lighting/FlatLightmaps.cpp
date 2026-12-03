#include "FlatLightmaps.hpp"
#include <array>
#include <blackout/ServiceRef.hpp>
#include <cstdio>

namespace rt
{
    FlatLightmaps FlatLightmaps::s_Instance;

    namespace
    {
        // above replacements that rewrite textures, such as upscaled copies
        constexpr int s_Priority = 200;
        constexpr std::uint32_t s_Side = 4;
    }

    bool FlatLightmaps::publish(const blackout::ModAPI& api)
    {
        static constexpr blackout::TextureSource s_Source{ s_Priority, wants, load, revision };
        s_Instance.m_API = &api;
        return s_Source.publish(api, "flat-lightmaps");
    }

    void FlatLightmaps::prepare()
    {
        auto& self = s_Instance;
        if (self.m_API && !self.m_Worker.joinable())
            self.m_Worker = std::jthread([](std::stop_token stop)
            {
                s_Instance.collect(stop);
            });
    }

    void FlatLightmaps::flatten(bool flat)
    {
        if (flat)
            prepare();
        s_Instance.m_Flat = flat;
    }

    void FlatLightmaps::release()
    {
        s_Instance.m_Worker = {};
        s_Instance.m_API = nullptr;
    }

    void FlatLightmaps::collect(std::stop_token stop)
    {
        blackout::ServiceRef<blackout::TextureCatalog> catalog(*m_API, blackout::TextureCatalogService);
        blackout::ServiceRef<blackout::TextureUsages> usages(*m_API, blackout::TextureUsageService);
        if (!catalog || !usages)
        {
            m_API->log("Ray tracing: this Runtime cannot tell which textures are lightmaps");
            return;
        }
        const auto count = catalog->count();
        for (std::uint32_t i = 0; i < count && !stop.stop_requested(); ++i)
        {
            blackout::CatalogTexture texture{};
            blackout::TextureUsage usage{};
            // a texture some material shows as a picture keeps it
            if (catalog->get(i, texture) && usages->get(i, usage) && usage.Roles == blackout::TextureRole::Lightmap)
                m_Lightmaps.insert(texture.Key);
        }
        if (stop.stop_requested())
            return;
        char message[64];
        std::snprintf(message, sizeof(message), "Ray tracing: %zu lightmaps on the disc", m_Lightmaps.size());
        m_API->log(message);
        m_Ready = true;
    }

    bool FlatLightmaps::wants(const blackout::TextureInfo& texture)
    {
        const auto& self = s_Instance;
        return self.m_Flat && self.m_Ready && self.m_Lightmaps.contains(texture.Key);
    }

    bool FlatLightmaps::load(const blackout::TextureInfo&, const blackout::TextureImage& original, const blackout::TextureOutput& output)
    {
        if (!original.LevelCount || !original.Width || !original.Height)
            return false;
        const auto& level = original.Levels[0];
        std::array<std::uint64_t, 4> sum{};
        std::uint64_t texels{};
        for (std::uint32_t y = 0; y < original.Height; ++y)
        {
            const auto* pixel = level.Data + std::size_t(y) * level.Pitch;
            for (std::uint32_t x = 0; x < original.Width; ++x, pixel += 4)
            {
                // atlas space no surface uses is blank
                if (!(pixel[0] | pixel[1] | pixel[2] | pixel[3]))
                    continue;
                for (int channel = 0; channel < 4; ++channel) sum[channel] += pixel[channel];
                ++texels;
            }
        }
        if (!texels)
            return false;
        std::array<std::uint8_t, s_Side * s_Side * 4> flat{};
        for (std::size_t i = 0; i < flat.size(); ++i) flat[i] = std::uint8_t((sum[i % 4] + texels / 2) / texels);
        return output.submitBGRA(s_Side, s_Side, flat.data(), s_Side * 4);
    }

    std::uint64_t FlatLightmaps::revision()
    {
        return s_Instance.m_Flat && s_Instance.m_Ready;
    }
}
