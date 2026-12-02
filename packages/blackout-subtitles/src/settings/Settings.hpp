#pragma once

#include <array>
#include <atomic>
#include <blackout/ModAPI.hpp>

namespace subtitles
{
    class Settings
    {
    public:
        enum Control
        {
            Enabled,
            Background,
            Scale,
            Emphasis,
            Enemies,
            Count
        };

        static constexpr char Service[] = "subtitles.settings.1";
        static bool publish(const blackout::ModAPI& api);

        static bool enabled()
        {
            return s_Values[Enabled] != 0;
        }

        static bool enemies()
        {
            return s_Values[Enemies] != 0;
        }

        static bool background()
        {
            return s_Values[Background] != 0;
        }

        static bool emphasis()
        {
            return s_Values[Emphasis] != 0;
        }

        static int scale()
        {
            return s_Values[Scale];
        }

    private:
        static const blackout::ModAPI* s_API;
        static std::array<std::atomic<int>, Count> s_Values;
        static bool initialize(const blackout::ModAPI& api);
        static void value(int control, int step, char* text, std::size_t size);
        static void reset();
    };
}
