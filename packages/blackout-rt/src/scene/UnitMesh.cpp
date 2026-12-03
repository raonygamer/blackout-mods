#include "UnitMesh.hpp"
#include "LevelLayouts.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace rt
{
    namespace
    {
        // far above anything a retail unit holds, to stop on memory that is not a unit
        constexpr std::uint32_t s_MaxZones = 4096, s_MaxBatches = 4096, s_MaxDraws = 4096;
        constexpr std::size_t s_MaxVertices = 4u << 20;

        template <class T>
        bool readArray(const UnitMesh::Reader& reader, std::uint32_t address, std::size_t count, std::vector<T>& out)
        {
            out.resize(count);
            return !count || (address && reader(address, out.data(), count * sizeof(T)));
        }

        class BatchReader
        {
        public:
            BatchReader(const UnitMesh::Reader& reader, UnitMesh& mesh) :
                m_Reader(reader),
                m_Mesh(mesh)
            {
            }

            void read(std::uint32_t address, const retail::Batch& batch)
            {
                retail::Material material{};
                if (batch.Stride < 12 || batch.Stride > 256 || !batch.DrawCount || batch.DrawCount > s_MaxDraws || !m_Reader(batch.Material, &material, sizeof(material)) ||
                    (material.Flags & (retail::Material::Blended | retail::Material::CutOut)))
                    return;
                if (!readArray(m_Reader, batch.Draws, batch.DrawCount, m_Draws))
                    return;
                m_Triangles.clear();
                std::uint32_t vertices = 0;
                for (const auto& draw : m_Draws)
                    vertices = std::max(vertices, readDraw(draw));
                if (!vertices || m_Mesh.Positions.size() / 3 + vertices > s_MaxVertices)
                    return;
                // the buffer holds its physical address, in the same window of memory as the batch
                const auto data = (batch.VertexData & 0x0FFFFFFF) | (address & 0xF0000000);
                if (!readArray(m_Reader, data, std::size_t(vertices - 1) * batch.Stride + 12, m_Bytes))
                    return;
                const auto base = static_cast<std::uint32_t>(m_Mesh.Positions.size() / 3);
                m_Mesh.Positions.resize(m_Mesh.Positions.size() + std::size_t(vertices) * 3);
                float* out = m_Mesh.Positions.data() + std::size_t(base) * 3;
                for (std::uint32_t i = 0; i < vertices; ++i, out += 3)
                {
                    std::memcpy(out, m_Bytes.data() + std::size_t(i) * batch.Stride, 12);
                    // a vertex no triangle uses may hold anything
                    if (!std::isfinite(out[0]) || !std::isfinite(out[1]) || !std::isfinite(out[2]))
                        out[0] = out[1] = out[2] = 0;
                }
                for (const auto index : m_Triangles)
                    m_Mesh.Indices.push_back(base + index);
            }

        private:
            // appends the draw's triangles, returns how many vertices they reach into the batch
            std::uint32_t readDraw(const retail::Draw& draw)
            {
                const std::uint32_t count = draw.IndexCount & 0xFFFF;
                const bool strip = draw.Primitive == retail::Draw::TriangleStrip;
                if (count < 3 || (!strip && draw.Primitive != retail::Draw::TriangleList) || !readArray(m_Reader, draw.Indices, count, m_Indices))
                    return 0;
                std::uint32_t vertices = 0;
                for (std::uint32_t i = 0; i + 2 < count; i += strip ? 1 : 3)
                {
                    const std::uint16_t a = m_Indices[i], b = m_Indices[i + 1], c = m_Indices[i + 2];
                    // strips are stitched together with degenerate triangles
                    if (a == b || b == c || a == c)
                        continue;
                    const bool flipped = strip && (i & 1);
                    m_Triangles.push_back(flipped ? b : a);
                    m_Triangles.push_back(flipped ? a : b);
                    m_Triangles.push_back(c);
                    vertices = std::max({ vertices, a + 1u, b + 1u, c + 1u });
                }
                return vertices;
            }

            const UnitMesh::Reader& m_Reader;
            UnitMesh& m_Mesh;
            std::vector<retail::Draw> m_Draws;
            std::vector<std::uint16_t> m_Indices;
            std::vector<std::uint32_t> m_Triangles;
            std::vector<std::uint8_t> m_Bytes;
        };
    }

    bool UnitMesh::read(std::uint32_t unit, const Reader& reader, UnitMesh& mesh)
    {
        mesh = {};
        retail::Unit header{};
        if (!unit || !reader(unit, &header, sizeof(header)) || !header.ZoneCount || header.ZoneCount > s_MaxZones)
            return false;
        std::vector<retail::Zone> zones;
        if (!readArray(reader, header.Zones, header.ZoneCount, zones))
            return false;
        BatchReader batches(reader, mesh);
        std::vector<retail::Batch> list;
        for (const auto& zone : zones)
        {
            if (zone.BatchCount > s_MaxBatches || !readArray(reader, zone.Batches, zone.BatchCount, list))
                continue;
            for (std::size_t i = 0; i < list.size(); ++i)
                batches.read(zone.Batches + static_cast<std::uint32_t>(i * sizeof(retail::Batch)), list[i]);
        }
        return !mesh.Indices.empty();
    }
}
