#include "Page.hpp"
#include <algorithm>
#include <blackout/ModSettings.hpp>
#include <chrono>
#include <cstdio>

namespace upscaler
{
    namespace
    {
        constexpr const char* s_Scales[]{ "2X", "3X", "4X" };
        constexpr const char* s_Models[]{ "GENERAL", "ANIME", "FAST" };
        constexpr const char* s_Tiles[]{ "AUTO", "32", "64", "100", "200" };
        constexpr const char* s_Loads[]{ "BACKGROUND", "FULL" };
        constexpr const char* s_Formats[]{ "BC7", "LOSSLESS" };
        constexpr const char* s_Devices[]{ "AUTO", "FIRST", "SECOND", "THIRD" };

        constexpr blackout::ModSetting s_Settings[]{
            blackout::ModSetting::status("state", "STATE"),
            blackout::ModSetting::action("generate", "GENERATE"),
            blackout::ModSetting::action("stop", "STOP"),
            blackout::ModSetting::action("delete", "DELETE CACHE"),
            blackout::ModSetting::toggle("use", "USE UPSCALED TEXTURES", true),
            blackout::ModSetting::choice("scale", "SCALE", s_Scales, 2),
            blackout::ModSetting::choice("model", "MODEL", s_Models),
            blackout::ModSetting::toggle("augment", "EXTRA PASSES"),
            blackout::ModSetting::choice("tile", "TILE SIZE", s_Tiles),
            blackout::ModSetting::choice("load", "GPU USE", s_Loads),
            blackout::ModSetting::choice("format", "CACHE FORMAT", s_Formats),
            blackout::ModSetting::choice("device", "GPU", s_Devices),
        };

        enum Row : std::size_t
        {
            State,
            Generate,
            Stop,
            Delete,
            Use,
            Scale,
            ModelRow,
            Augment,
            Tile,
            Load,
            Format,
            Device
        };

        using Settings = blackout::ModSettingsPage<s_Settings>;

        // deleting takes a second press this soon after the first
        constexpr std::chrono::seconds s_Confirm{ 4 };

        // the menu thread's
        Generator* s_Generator{};
        Cache* s_Cache{};
        std::chrono::steady_clock::time_point s_Armed;

        bool armed()
        {
            return std::chrono::steady_clock::now() - s_Armed < s_Confirm;
        }

        bool busy(Phase phase)
        {
            return phase != Phase::Idle;
        }

        void describeState(const Progress& progress, char* text, std::size_t size)
        {
            switch (progress.Phase)
            {
            case Phase::Reading:
                std::snprintf(text, size, "READING THE DISC");
                return;
            case Phase::Starting:
                std::snprintf(text, size, "STARTING");
                return;
            case Phase::Generating:
                std::snprintf(text, size, "GENERATING %u OF %u", progress.Ready, progress.Total);
                return;
            case Phase::Stopping:
                std::snprintf(text, size, "STOPPING");
                return;
            case Phase::Deleting:
                std::snprintf(text, size, "DELETING");
                return;
            case Phase::Idle:
                break;
            }
            if (!progress.Problem.empty())
                std::snprintf(text, size, "%s", progress.Problem.c_str());
            else if (!progress.Ready)
                std::snprintf(text, size, "NOT GENERATED");
            else if (progress.Ready < progress.Total)
                std::snprintf(text, size, "%u OF %u READY", progress.Ready, progress.Total);
            else
                std::snprintf(text, size, "GENERATED, %u TEXTURES", progress.Total);
        }

        constexpr blackout::ModSettingHooks s_Hooks{
            [](std::size_t row, char* text, std::size_t size)
        {
            if (!s_Generator)
                return;
            const auto progress = s_Generator->progress();
            if (row == State)
                describeState(progress, text, size);
            else if (row == Generate && progress.Phase == Phase::Idle)
                std::snprintf(text, size, "%s", !progress.Total ? "" : progress.Ready == progress.Total ? "DONE"
                                                                   : progress.Ready                     ? "CONTINUE"
                                                                                                        : "");
            else if (row == Delete && armed())
                std::snprintf(text, size, "PRESS AGAIN");
            else if (row == Delete && progress.Bytes)
                std::snprintf(text, size, "%llu MB", static_cast<unsigned long long>((progress.Bytes + (1u << 20) - 1) >> 20));
        },
            [](std::size_t row)
        {
            if (!s_Generator)
                return false;
            const auto progress = s_Generator->progress();
            switch (row)
            {
            case State:
            case Use:
                return true;
            case Generate:
                return !busy(progress.Phase) && progress.Ready < progress.Total;
            case Stop:
                return progress.Phase == Phase::Starting || progress.Phase == Phase::Generating;
            case Delete:
                return !busy(progress.Phase) && progress.Bytes > 0;
            default:
                return progress.Phase == Phase::Idle || progress.Phase == Phase::Reading;
            }
        },
            [](std::size_t row)
        {
            if (!s_Generator)
                return;
            if (row == Generate)
                s_Generator->generate();
            else if (row == Stop)
                s_Generator->stop();
            else if (row == Delete)
            {
                if (!armed())
                {
                    s_Armed = std::chrono::steady_clock::now();
                    return;
                }
                s_Armed = {};
                s_Generator->erase();
            }
        },
            [](std::size_t row)
        {
            if (row != Generate || !s_Generator)
                return -1.f;
            const auto progress = s_Generator->progress();
            if (progress.Phase != Phase::Starting && progress.Phase != Phase::Generating && progress.Phase != Phase::Stopping)
                return -1.f;
            return progress.Total ? static_cast<float>(progress.Ready) / static_cast<float>(progress.Total) : 0.f;
        }
        };

        void changed(std::size_t row)
        {
            if (row == Use)
                s_Cache->use(Settings::enabled(Use));
            else if (s_Generator)
                s_Generator->configure(Page::options());
        }
    }

    bool Page::publish(const blackout::ModAPI& api, Cache& cache)
    {
        s_Cache = &cache;
        if (!Settings::publish(api, "TEXTURE UPSCALER", changed, &s_Hooks))
            return false;
        cache.use(Settings::enabled(Use));
        return true;
    }

    Options Page::options()
    {
        constexpr int tiles[]{ 0, 32, 64, 100, 200 };
        Options options;
        options.Scale = static_cast<std::uint32_t>(Settings::value(Scale) + 2);
        options.Model = static_cast<Model>(Settings::value(ModelRow));
        options.Augment = Settings::enabled(Augment);
        options.Tile = tiles[Settings::value(Tile)];
        options.Background = Settings::value(Load) == 0;
        options.Compress = Settings::value(Format) == 0;
        options.Device = Settings::value(Device) - 1;
        return options;
    }

    void Page::attach(Generator* generator)
    {
        s_Generator = generator;
    }
}
