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

    enum class Effort // of the BC7 compressor
    {
        Fast,
        Normal,
        Best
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
        int Rest{ 100 };  // in the background, per cent of a texture's time the device then rests
        // percentages and passes of the pull back towards the original. The defaults keep its grain, contrast and
        // colour without bringing back its compression blocks
        int Merge{ 75 }, MergePasses{ 2 };
        // alpha that gates a reflection, whose strength the game reads from it
        int MaskMerge{ 100 }, MaskPasses{ 3 };
        int AlphaMerge{}; // any other alpha, with the colour's passes
        bool FullMips{};  // down to one texel instead of the smallest mip the game stores
        upscaler::Effort Effort{ upscaler::Effort::Normal };
        int Threads{}; // compressing, 0 takes a share of the processor

        // raised when the same options would produce different files, which starts new caches
        static constexpr const char* Revision = "-2";

        // names the cache that holds what these options produce. Only what differs from the defaults is added
        std::string profile() const
        {
            constexpr const char* names[]{ "general", "anime", "fast" };
            const Options defaults;
            auto name = std::string(names[static_cast<int>(Model)]) + "-x" + std::to_string(Scale) + (Augment ? "-tta" : "") + (Compress ? "-bc7" : "-rgba");
            if (Compress && Effort != defaults.Effort)
                name += "-q" + std::to_string(static_cast<int>(Effort));
            if (Merge != defaults.Merge || MergePasses != defaults.MergePasses)
                name += "-c" + std::to_string(Merge) + "p" + std::to_string(MergePasses);
            if (MaskMerge != defaults.MaskMerge || MaskPasses != defaults.MaskPasses)
                name += "-m" + std::to_string(MaskMerge) + "p" + std::to_string(MaskPasses);
            if (AlphaMerge != defaults.AlphaMerge)
                name += "-a" + std::to_string(AlphaMerge);
            if (FullMips)
                name += "-mips";
            return name + Revision;
        }
    };
}
