#pragma once
#include "FrameReport.hpp"
#include <blackout/ModAPI.hpp>

namespace development
{
    class FrameCapture
    {
    public:
        static bool publish(const blackout::ModAPI& api);

    private:
        static FrameCapture s_Instance;
        FrameReport m_Report;
        std::filesystem::path m_Root, m_Directory;
        std::uint64_t m_Frame{};
        std::uint32_t m_Target{};
        const blackout::ModAPI* m_API{};
        bool begin(std::uint64_t frame, bool requested);
        void target(const blackout::TraceReadback& reader, std::uint32_t address);
        void image(const blackout::TraceReadback& reader, const blackout::TraceTarget& target, const char* label, float scale);
        void end(const blackout::TraceReadback& reader, const blackout::TraceTarget& target);
    };
}
