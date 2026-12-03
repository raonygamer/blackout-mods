#pragma once
#include <cstdint>
#include <functional>
#include <vector>

namespace rt
{
    // A unit's static level geometry in world space, as one triangle list.
    struct UnitMesh
    {
        std::vector<float> Positions; // x, y, z
        std::vector<std::uint32_t> Indices;

        std::size_t triangles() const
        {
            return Indices.size() / 3;
        }

        // Copies guest bytes, false when they cannot be read.
        using Reader = std::function<bool(std::uint32_t address, void* out, std::size_t size)>;

        // Reads a loaded unit, its offsets already turned into addresses. Blended and cut out batches
        // are left out: neither blocks light as a solid triangle would.
        static bool read(std::uint32_t unit, const Reader& reader, UnitMesh& mesh);
    };
}
