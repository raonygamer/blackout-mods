#pragma once
#include <blackout/RenderTrace.hpp>
#include <cstdio>
#include <filesystem>
#include <set>
#include <vector>

namespace development
{
    class FrameReport
    {
    public:
        bool open(const std::filesystem::path& directory);
        void close();
        ~FrameReport();
        void event(const blackout::TraceEvent& event);
        void draw(const blackout::TraceDraw& draw);
        bool wantsShader(bool vertex, std::uint64_t key) const;
        void shader(bool vertex, std::uint64_t key, const char* source, std::size_t size);
        void presenting(const blackout::TraceTarget& target);

        unsigned position() const
        {
            return m_Position;
        }

    private:
        std::filesystem::path m_Directory;
        FILE* m_File{};
        unsigned m_Position{};
        std::set<std::pair<bool, std::uint64_t>> m_Shaders;
        std::vector<std::array<std::uint32_t, 26>> m_Lights;
        void inputs(const blackout::TraceDraw& draw);
    };
}
