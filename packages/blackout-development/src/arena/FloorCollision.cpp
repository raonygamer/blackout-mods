#include "FloorCollision.hpp"
#include <algorithm>
#include <blackout/GAllocator.hpp>
#include <cmath>

namespace development
{
    namespace
    {
        blackout::GPointer<LevelMesh> mesh(std::uint32_t world, std::uint32_t index)
        {
            return blackout::GPointer<LevelMesh>(world + LevelMesh::Offset + index * LevelMesh::Size);
        }
    }

    bool FloorCollision::prepare(const std::array<float, 3>& centre, float reach)
    {
        if (!m_Floor)
            m_Floor = blackout::GAllocator::allocate<Floor>(1);
        if (!m_Floor)
            return false;
        const auto base = m_Floor.address();
        const float left = centre[0] - reach, right = centre[0] + reach, back = centre[2] - reach, front = centre[2] + reach, height = centre[1];
        Floor floor{};
        floor.Tree.Minimum = { left, height - 1, back, 1 };
        floor.Tree.Maximum = { right, height + 1, front, 1 };
        floor.Tree.Leaves = base + std::uint32_t(offsetof(Floor, Leaf));
        floor.Tree.Compressed = 1;
        floor.Leaf.Polygons = base + std::uint32_t(offsetof(Floor, Polygons));
        floor.Leaf.Vertices = base + std::uint32_t(offsetof(Floor, Vertices));
        const std::array<float, 3> low{ left, height, back };
        for (std::size_t axis = 0; axis < low.size(); ++axis)
            floor.Leaf.Origin[axis] = std::int8_t(std::floor(low[axis] / CollisionLeaf::Cell));
        floor.Leaf.Stride = sizeof(CollisionPolygon);
        floor.Leaf.Count = std::uint8_t(floor.Polygons.size());
        floor.Polygons = { { { { 0, 2, 1, 3 }, 0 }, { { 0, 1, 2, 3 }, 0 } } };
        const std::array<std::array<float, 3>, 4> corners{ { { left, height, back }, { right, height, back }, { left, height, front }, { right, height, front } } };
        for (std::size_t corner = 0; corner < corners.size(); ++corner)
            for (std::size_t axis = 0; axis < 3; ++axis)
            {
                // rounded down, so the floor never rises above the feet it was placed at
                const float within = corners[corner][axis] - float(floor.Leaf.Origin[axis]) * CollisionLeaf::Cell;
                floor.Vertices[corner][axis] = std::uint16_t(std::clamp(within / CollisionLeaf::Step, 0.f, 65535.f));
            }
        *m_Floor = floor;
        return true;
    }

    // An ordinary surface of the level, from the tree's first leaf: it decides sounds and marks.
    std::uint32_t FloorCollision::surfaceOf(std::uint32_t tree)
    {
        const blackout::GPointer<CollisionTree> level(tree);
        if (!level->Compressed || !level->Leaves)
            return 0;
        const blackout::GPointer<CollisionLeaf> leaf(level->Leaves);
        if (!leaf->Polygons || leaf->Stride < sizeof(CollisionPolygon))
            return 0;
        for (std::uint32_t i = 0; i < leaf->Count; ++i)
        {
            const auto surface = blackout::GPointer<CollisionPolygon>(leaf->Polygons + i * leaf->Stride)->Surface;
            if (!(surface & CollisionPolygon::PassedByShots))
                return surface;
        }
        return 0;
    }

    void FloorCollision::apply(std::uint32_t world)
    {
        if (!m_Floor)
            return;
        for (std::uint32_t i = 0; i < LevelMesh::Count; ++i)
        {
            const auto level = mesh(world, i);
            if (!level->Active || !level->Collision || !level->Collision->Tree || level->Collision->Tree == m_Floor.address())
                continue;
            m_Replaced[i] = { level->Collision.address(), level->Collision->Tree };
            if (const auto surface = surfaceOf(level->Collision->Tree))
                for (auto& polygon : m_Floor->Polygons) polygon.Surface = surface;
            level->Collision->Tree = m_Floor.address();
        }
    }

    void FloorCollision::restore(std::uint32_t world)
    {
        for (std::uint32_t i = 0; i < LevelMesh::Count; ++i)
        {
            const auto level = mesh(world, i);
            // a mesh that streamed out took its own data with it
            if (m_Replaced[i].Data && level->Collision.address() == m_Replaced[i].Data && level->Collision->Tree == m_Floor.address())
                level->Collision->Tree = m_Replaced[i].Tree;
            m_Replaced[i] = {};
        }
    }
}
