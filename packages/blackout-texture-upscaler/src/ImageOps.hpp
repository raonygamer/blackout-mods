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

    // How far an enlargement is pulled back towards its original.
    struct Fidelity
    {
        float Strength; // of each correction, 0 to 1
        int Passes;
    };

    // Brings back what an enlargement lost, such as grain, contrast and overall colour: each pass measures how the
    // reduced result differs from the original and adds that difference back. What is finer than the original stays.
    void restore(Pixels& result, const Pixels& original, bool repeats, Fidelity colour, Fidelity alpha);
}
