#pragma once
#include <cstdint>
#include <vector>

namespace upscaler
{
    // A BGRA8 image.
    struct Pixels
    {
        std::uint32_t Width{}, Height{};
        std::vector<std::uint8_t> Data;

        void resize(std::uint32_t width, std::uint32_t height)
        {
            Width = width;
            Height = height;
            Data.resize(std::size_t(width) * height * 4);
        }
    };

    // a margin around the image, from the opposite edge for a texture that repeats, otherwise from its own
    Pixels pad(const Pixels& image, std::uint32_t margin, bool repeats);
    Pixels crop(const Pixels& image, std::uint32_t margin);
    // reduces by averaging the covered area; neither side may grow
    Pixels shrink(const Pixels& image, std::uint32_t width, std::uint32_t height);
}
