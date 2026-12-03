#pragma once
#include "ImageOps.hpp"
#include <cstdint>
#include <filesystem>

namespace upscaler
{
    struct Compression
    {
        bool BC7{ true };
        std::uint32_t Partitions{ 16 }; // of mode 1 that are tried, 0 to 64
        std::uint32_t Refinement{};     // 0 to 4
        std::uint32_t Threads{};        // 0 takes a share of the processor
    };

    // Writes an image and its mips, levels counting the image itself, as a DDS, BC7 compressed or as it is. BC7 needs
    // sides that are multiples of 4, and an image without them stays uncompressed. The file appears whole or not at all.
    bool writeDDS(const std::filesystem::path& path, const Pixels& image, std::uint32_t levels, const Compression& compression);
}
