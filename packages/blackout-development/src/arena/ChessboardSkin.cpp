#include "ChessboardSkin.hpp"
#include <algorithm>
#include <blackout/ServiceRef.hpp>
#include <cstdio>
#include <string_view>
#include <vector>

namespace development
{
    ChessboardSkin ChessboardSkin::s_Instance;

    namespace
    {
        constexpr std::uint32_t s_Cells = 8;
        constexpr std::uint8_t s_Light = 0xC8, s_Dark = 0x48;

        bool levelPath(std::string_view path)
        {
            return path.starts_with("levels/") && path.find("/fpguns/") == std::string_view::npos;
        }
    }

    bool ChessboardSkin::initialize(const blackout::ModAPI& api)
    {
        static constexpr blackout::TextureSource s_Source{ 100, wants, load, revision };
        s_Instance.m_API = &api;
        return s_Source.publish(api, "chessboard");
    }

    void ChessboardSkin::release()
    {
        auto& self = s_Instance;
        self.m_Stop = true;
        if (self.m_Worker.joinable())
            self.m_Worker.join();
    }

    bool ChessboardSkin::available()
    {
        return s_Instance.m_API != nullptr;
    }

    bool ChessboardSkin::enabled()
    {
        return s_Instance.m_Enabled;
    }

    bool ChessboardSkin::preparing()
    {
        return s_Instance.m_Enabled && !s_Instance.m_Ready;
    }

    void ChessboardSkin::setEnabled(bool enabled)
    {
        auto& self = s_Instance;
        if (!self.m_API || self.m_Enabled.exchange(enabled) == enabled)
            return;
        // the disc's catalogue takes a while to read the first time
        if (enabled && !self.m_Started.exchange(true))
            self.m_Worker = std::thread([]
            {
                s_Instance.collect();
            });
        ++self.m_Revision;
    }

    void ChessboardSkin::collect()
    {
        blackout::ServiceRef<blackout::TextureCatalog> catalog(*m_API, blackout::TextureCatalogService);
        if (!catalog)
        {
            m_API->log("Chessboard: this Runtime has no texture catalogue");
            return;
        }
        const auto count = catalog->count();
        for (std::uint32_t i = 0; i < count && !m_Stop; ++i)
        {
            blackout::CatalogTexture texture{};
            if (!catalog->get(i, texture))
                continue;
            for (std::uint32_t path = 0; path < texture.PathCount; ++path)
                if (levelPath(texture.Paths[path]))
                {
                    m_Level.insert(texture.Key);
                    break;
                }
        }
        if (m_Stop)
            return;
        char message[80];
        std::snprintf(message, sizeof(message), "Chessboard: %zu level textures", m_Level.size());
        m_API->log(message);
        m_Ready = true;
        ++m_Revision;
    }

    bool ChessboardSkin::wants(const blackout::TextureInfo& texture)
    {
        const auto& self = s_Instance;
        return self.m_Enabled && self.m_Ready && self.m_Level.contains(texture.Key);
    }

    bool ChessboardSkin::load(const blackout::TextureInfo&, const blackout::TextureImage& original, const blackout::TextureOutput& output)
    {
        if (!original.LevelCount || !original.Width || !original.Height)
            return false;
        const auto& source = original.Levels[0];
        const std::uint32_t pitch = original.Width * 4, cell = std::max(1u, original.Width / s_Cells);
        std::vector<std::uint8_t> pixels(std::size_t(pitch) * original.Height);
        for (std::uint32_t y = 0; y < original.Height; ++y)
            for (std::uint32_t x = 0; x < original.Width; ++x)
            {
                auto* pixel = &pixels[std::size_t(y) * pitch + x * 4];
                const auto shade = (x / cell + y / cell) % 2 ? s_Dark : s_Light;
                pixel[0] = pixel[1] = pixel[2] = shade;
                // cut-outs and blending keep their shape
                pixel[3] = y < source.Rows ? source.Data[std::size_t(y) * source.Pitch + x * 4 + 3] : 0xFF;
            }
        return output.submitBGRA(original.Width, original.Height, pixels.data(), pitch);
    }

    std::uint64_t ChessboardSkin::revision()
    {
        return s_Instance.m_Revision;
    }
}
