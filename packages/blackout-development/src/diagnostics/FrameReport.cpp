#include "FrameReport.hpp"
#include <algorithm>
#include <bit>

namespace development
{
    bool FrameReport::open(const std::filesystem::path& directory)
    {
        close();
        m_Directory = directory;
        m_File = _wfopen((directory / "frame.txt").c_str(), L"w");
        return m_File != nullptr;
    }

    FrameReport::~FrameReport()
    {
        close();
    }

    void FrameReport::close()
    {
        if (m_File)
            std::fclose(m_File);
        m_File = nullptr;
        m_Position = 0;
        m_Shaders.clear();
        m_Lights.clear();
    }

    void FrameReport::event(const blackout::TraceEvent& e)
    {
        const auto index = m_Position++;
        using enum blackout::TraceEventKind;
        switch (e.Kind)
        {
        case DepthCopy:
            std::fprintf(m_File, "%04u depth copy %08X to %08X\n", index, e.Source, e.Destination);
            break;
        case Copy:
            std::fprintf(m_File, "%04u copy %08X %s to %08X\n", index, e.Source, e.Target ? (e.Written ? "target" : "idle target") : "memory", e.Destination);
            break;
        case ForegroundBegin:
        case ForegroundEnd:
            std::fprintf(m_File, "%04u HUD %s rt %08X ds %08X\n", index, e.Kind == ForegroundBegin ? "begin" : "end", e.Source, e.Destination);
            break;
        case DrawList:
            std::fprintf(m_File, "%04u draw list %u -> %u rt %08X\n", index, e.Source, e.Color, e.Destination);
            break;
        case Clear:
            std::fprintf(m_File, "%04u clear rt %08X ds %08X flags %X color %08X z %.3f\n", index, e.Source, e.Destination, e.Flags, e.Color, e.Depth);
            break;
        }
    }

    void FrameReport::draw(const blackout::TraceDraw& d)
    {
        const auto index = m_Position++;
        const auto& color = d.PixelConstants[0];
        std::fprintf(m_File, "%04u draw rt %08X ds %08X prim %u count %u vs %08X ps %08X blend %u %X %X zen %u %X zwrite %u zbias %d %.2f cull %u cw %X c0 %.3f %.3f %.3f %.3f", index, d.ColorTarget, d.DepthTarget, d.Primitive, d.Count, d.VertexShader, d.PixelShader, d.Blend, d.SourceBlend, d.DestBlend, d.DepthEnabled, d.DepthFunction, d.DepthWrite, d.DepthBias, d.SlopeBias, d.Cull, d.WriteMask, color[0], color[1], color[2], color[3]);
        for (std::size_t i = 0; i < d.Textures.size(); ++i)
        {
            const auto& t = d.Textures[i];
            if (!t.Present)
                continue;
            std::fprintf(m_File, " | t%zu %08X fmt %X %ux%u%s%s", i, t.Data, t.Format, t.Width, t.Height, t.Target ? " target" : "", t.Bound ? "" : " unbound");
            std::fprintf(m_File, " mips=%u min=%u mag=%u mip=%u bias=%.4g maxmip=%u aniso=%u", t.Mips, t.Min, t.Mag, t.Mip, t.Bias, t.MaxMip, t.Anisotropy);
            std::fprintf(m_File, " host-filter=%u host-aniso=%u host-bias=%.4g lod=%.4g..%.4g", t.HostFilter, t.HostAnisotropy, t.HostBias, t.MinLOD, t.MaxLOD);
            if (t.Bound)
                std::fprintf(m_File, " uploaded=%llux%u", static_cast<unsigned long long>(t.ResourceWidth), t.ResourceHeight);
        }
        if (d.Count <= 6)
            inputs(d);
        std::fputc('\n', m_File);
        for (std::size_t i = 0; i < d.LightCount; ++i)
        {
            const auto& light = d.Lights[i];
            if (!(d.LightMask & (1u << i)) || (light[0] != 1 && light[0] != 2) || std::ranges::find(m_Lights, light) != m_Lights.end())
                continue;
            m_Lights.push_back(light);
            std::fprintf(m_File, "Local light %zu slot=%zu draw=%u type=%u data", m_Lights.size() - 1, i, index, light[0]);
            for (std::size_t j = 1; j < light.size(); ++j) std::fprintf(m_File, " %.9g", std::bit_cast<float>(light[j]));
            std::fputc('\n', m_File);
        }
    }

    void FrameReport::inputs(const blackout::TraceDraw& d)
    {
        std::fprintf(m_File, "\n     verts");
        const auto stride = 4u * std::popcount(d.VertexRegisters);
        const auto vertices = stride ? std::min<std::size_t>(4, d.VertexFloatCount / stride) : 0;
        for (std::size_t v = 0; v < vertices; ++v)
        {
            std::fprintf(m_File, " [");
            for (unsigned j = 0; j < stride; ++j) std::fprintf(m_File, " %g", d.Vertices[v * stride + j]);
            std::fprintf(m_File, " ]");
        }
        for (std::size_t i = 0; i < d.VertexConstantCount; ++i)
        {
            const auto& v = d.VertexConstants[i];
            if (v[0] || v[1] || v[2] || v[3])
                std::fprintf(m_File, "\n     c%d %g %g %g %g", static_cast<int>(i) + d.FirstVertexConstant, v[0], v[1], v[2], v[3]);
        }
        std::fprintf(m_File, "\n     pc");
        for (std::size_t i = 0; i < d.PixelConstantCount; ++i)
        {
            const auto& v = d.PixelConstants[i];
            std::fprintf(m_File, " (%.3f %.3f %.3f %.3f)", v[0], v[1], v[2], v[3]);
        }
    }

    bool FrameReport::wantsShader(bool vertex, std::uint64_t key) const
    {
        return !m_Shaders.contains({ vertex, key });
    }

    void FrameReport::shader(bool vertex, std::uint64_t key, const char* source, std::size_t size)
    {
        char name[48];
        std::snprintf(name, sizeof(name), "%s_%016llX.hlsl", vertex ? "vs" : "ps", static_cast<unsigned long long>(key));
        if (FILE* file = _wfopen((m_Directory / name).c_str(), L"wb"))
        {
            const auto written = std::fwrite(source, 1, size, file);
            if (std::fclose(file) == 0 && written == size)
            {
                m_Shaders.emplace(vertex, key);
                std::fprintf(m_File, "     %s\n", name);
            }
        }
    }

    void FrameReport::presenting(const blackout::TraceTarget& t)
    {
        std::fprintf(m_File, "presenting %ux%u pixels (guest %ux%u)\n", t.Width, t.Height, t.GuestWidth, t.GuestHeight);
    }
}
