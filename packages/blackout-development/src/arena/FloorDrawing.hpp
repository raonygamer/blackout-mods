#pragma once
#include "ArenaLayout.hpp"
#include <blackout/GuestGraphicsMemory.hpp>

namespace development
{
    // A vertex buffer of our own in the level's format, drawn with whatever material a level batch brought.
    class FloorDrawing
    {
    public:
        bool prepare(const blackout::GuestGraphicsMemory& memory, const std::array<float, 3>& centre, float reach);
        void release(const blackout::GuestGraphicsMemory& memory);
        // The batch to draw instead of the given one, or zero when its material cannot carry the floor.
        std::uint32_t substitute(const blackout::GuestGraphicsMemory& memory, std::uint32_t batch, std::uint32_t material);

    private:
        struct Buffer
        {
            DrawBatch Batch; // the resource header comes first, as retiring requires
            DrawRecord Record;
            std::array<std::uint16_t, 12> Indices;
            std::array<LevelVertex, 4> Vertices;
        };

        std::uint32_t m_Buffer{};
        bool m_Lit{};
    };
}
