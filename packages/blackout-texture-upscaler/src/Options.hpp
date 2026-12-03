#pragma once
#include <cstdint>
#include <string>

namespace upscaler
{
    enum class Model
    {
        General,
        Anime,
        Fast
    };

    struct Options
    {
        upscaler::Model Model{};
        std::uint32_t Scale{ 4 };
        bool Augment{}; // test-time augmentation: eight passes for a little more quality
        bool Compress{ true };
        bool Background{ true };
        int Tile{};       // 0 chooses from the device's memory
        int Device{ -1 }; // -1 chooses

        // raised when the same options would produce different files, which starts new caches
        static constexpr const char* Revision = "-2";

        // names the cache that holds what these options produce
        std::string profile() const
        {
            constexpr const char* names[]{ "general", "anime", "fast" };
            return std::string(names[static_cast<int>(Model)]) + "-x" + std::to_string(Scale) + (Augment ? "-tta" : "") + (Compress ? "-bc7" : "-rgba") + Revision;
        }
    };
}
