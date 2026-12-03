#include "FloorDrawing.hpp"

namespace development
{
    namespace
    {
        constexpr float s_Tile = 8.f; // metres across one copy of the texture
    }

    bool FloorDrawing::prepare(const blackout::GuestGraphicsMemory& memory, const std::array<float, 3>& centre, float reach)
    {
        release(memory);
        m_Buffer = memory.allocate(sizeof(Buffer), 128);
        if (!m_Buffer)
            return false;
        const float left = centre[0] - reach, right = centre[0] + reach, back = centre[2] - reach, front = centre[2] + reach, height = centre[1];
        Buffer buffer{};
        buffer.Batch.Common = 1;
        buffer.Batch.Data = memory.physicalAddress(m_Buffer + std::uint32_t(offsetof(Buffer, Vertices)));
        buffer.Batch.Records = m_Buffer + std::uint32_t(offsetof(Buffer, Record));
        buffer.Batch.RecordCount = 1;
        buffer.Batch.Stride = sizeof(LevelVertex);
        buffer.Record.Maximum = { right, height, front, 0 };
        buffer.Record.Minimum = { left, height, back, 0 };
        buffer.Record.Primitive = DrawRecord::TriangleList;
        buffer.Record.IndexCount = std::uint32_t(buffer.Indices.size());
        buffer.Record.Indices = m_Buffer + std::uint32_t(offsetof(Buffer, Indices));
        // both windings, so culling cannot hide it
        buffer.Indices = { 0, 1, 2, 2, 1, 3, 0, 2, 1, 2, 3, 1 };
        const float span = 2 * reach / s_Tile;
        buffer.Vertices = { { { { left, height, back }, { 0, 0 }, {} }, { { right, height, back }, { span, 0 }, {} }, { { left, height, front }, { 0, span }, {} }, { { right, height, front }, { span, span }, {} } } };
        *blackout::GPointer<Buffer>(m_Buffer) = buffer;
        m_Lit = false;
        return true;
    }

    void FloorDrawing::release(const blackout::GuestGraphicsMemory& memory)
    {
        if (m_Buffer)
            memory.retireResource(m_Buffer);
        m_Buffer = 0;
    }

    std::uint32_t FloorDrawing::substitute(const blackout::GuestGraphicsMemory& memory, std::uint32_t batch, std::uint32_t material)
    {
        if (!m_Buffer || !batch || !material)
            return 0;
        const blackout::GPointer<DrawBatch> level(batch);
        if (level->Stride != sizeof(LevelVertex) || !level->Records || (blackout::GPointer<Material>(material)->Flags & Material::Blended))
            return 0;
        if (!m_Lit)
        {
            // borrow one point of the level's baked light; set once, before the buffer is first drawn
            const blackout::GPointer<DrawRecord> record(level->Records);
            if (!record->IndexCount || !record->Indices)
                return 0;
            const auto first = *blackout::GPointer<std::uint16_t>(record->Indices);
            const auto vertex = blackout::GPointer<LevelVertex>(memory.virtualAddress(level->Data)) + first;
            const auto light = vertex->Light;
            for (auto& corner : blackout::GPointer<Buffer>(m_Buffer)->Vertices) corner.Light = light;
            m_Lit = true;
        }
        return m_Buffer;
    }
}
