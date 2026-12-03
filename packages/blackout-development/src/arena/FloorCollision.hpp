#pragma once
#include "ArenaLayout.hpp"

namespace development
{
    // Puts one flat quad in place of the collision of every level mesh. Game thread only.
    class FloorCollision
    {
    public:
        bool prepare(const std::array<float, 3>& centre, float reach);
        void apply(std::uint32_t world); // again whenever a mesh streams in
        void restore(std::uint32_t world);

    private:
        struct Floor
        {
            CollisionTree Tree;
            CollisionLeaf Leaf;
            // the second faces down, so the floor stops anything from either side
            std::array<CollisionPolygon, 2> Polygons;
            std::array<std::array<std::uint16_t, 3>, 4> Vertices;
        };

        struct Replaced
        {
            std::uint32_t Data{}, Tree{};
        };

        static std::uint32_t surfaceOf(std::uint32_t tree);
        blackout::GPointer<Floor> m_Floor;
        std::array<Replaced, LevelMesh::Count> m_Replaced{};
    };
}
