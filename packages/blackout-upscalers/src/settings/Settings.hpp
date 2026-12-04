#pragma once
#include "fsr/Library.hpp"
#include <atomic>
#include <blackout/ModAPI.hpp>
#include <mutex>
#include <vector>

namespace upscalers
{
    // The UPSCALER and FRAME GEN. rows under Options > DISPLAY > MONITOR, the rows of the page UPSCALER opens, and
    // their choices.
    class Settings
    {
    public:
        bool publish(const blackout::ModAPI& api, bool supported, bool generation);
        // an upscaler is chosen
        bool active() const;
        // frame generation is on, over an upscaler
        bool generates() const;
        // render size per output size on each axis, or 0 to follow RENDER SCALE
        float renderRatio() const;
        float sharpness() const;
        // AMD's identifier of the chosen upscaler, 0 for the one its library picks
        std::uint64_t version() const;
        // the upscalers the library offers on this device
        void offer(const std::vector<Version>& versions);

    private:
        struct Choice
        {
            const char* Key;
            int Values, Default;
            std::atomic<int> Value{};
        };

        enum Control
        {
            Upscaler,
            Quality,
            Sharpness,
            Generation,
            Count
        };

        static void value(int control, int step, char* text, std::size_t size);
        static bool enabled(int control);
        static void reset();
        void store(Choice& choice, int value);
        // whether the library offers the upscaler a value of UPSCALER stands for; true until it has told
        bool offered(int value) const;

        Choice m_Choices[Control::Count]{ { "upscalers_upscaler", 5, 0 }, { "upscalers_quality", 6, 2 }, { "upscalers_sharpness", 6, 2 }, { "upscalers_frame_generation", 2, 0 } };
        const blackout::ModAPI* m_API{};
        mutable std::mutex m_Mutex;
        std::vector<Version> m_Versions;
        bool m_Supported{}, m_Generation{};
    };
}
