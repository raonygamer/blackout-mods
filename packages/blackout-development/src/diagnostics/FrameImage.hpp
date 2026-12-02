#pragma once
#include <blackout/RenderTrace.hpp>
#include <filesystem>

namespace development
{
    class FrameImage
    {
    public:
        static void save(const std::filesystem::path& path, const blackout::TraceReadback& reader, const blackout::TraceTarget& target, float scale);
    };
}
