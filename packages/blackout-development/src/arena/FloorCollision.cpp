#include "FloorCollision.hpp"
#include <blackout/GAllocator.hpp>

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
        floor.Leaf.Polygons = base + std::uint32_t(offsetof(Floor, Polygons));
        floor.Leaf.Vertices = base + std::uint32_t(offsetof(Floor, Vertices));
        floor.Leaf.Stride = 4;
        floor.Leaf.Count = std::uint8_t(floor.Polygons.size());
        floor.Vertices = { { { left, height, back }, { right, height, back }, { left, height, front }, { right, height, front } } };
        floor.Polygons = { { { 0, 2, 1, 3 }, { 0, 1, 2, 3 } } };
        *m_Floor = floor;
        return true;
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
