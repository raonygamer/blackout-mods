#pragma once
#include "ImageOps.hpp"
#include <filesystem>

namespace upscaler
{
    // Writes an image and its mips, levels counting the image itself, as a DDS, BC7 compressed or as it is. BC7 needs
    // sides that are multiples of 4, and an image without them stays uncompressed. The file appears whole or not at all.
    bool writeDDS(const std::filesystem::path& path, const Pixels& image, std::uint32_t levels, bool compress);
}
