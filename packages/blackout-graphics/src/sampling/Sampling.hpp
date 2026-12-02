#pragma once
#include <atomic>
#include <blackout/ModAPI.hpp>
#include <blackout/RasterSampling.hpp>
#include <blackout/SettingValues.hpp>

namespace graphics
{
    class Sampling
    {
    public:
        enum class Control
        {
            Samples,
            Filtering,
            Foreground
        };
        static constexpr char ValuesService[] = "graphics.sampling.settings.1";
        static bool includesForeground();
        static bool publish(const blackout::ModAPI& api);

    private:
        static void reset();
        static void value(int control, int step, char* text, std::size_t size);
        static std::uint32_t anisotropy(const blackout::TextureSampling& stage, std::uint32_t original);
        static const blackout::ModAPI* s_API;
        static std::atomic<bool> s_Foreground;
        static std::atomic<unsigned> s_Samples, s_Filtering;
    };
}
