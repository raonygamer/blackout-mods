#pragma once
#include "SpeechBank.hpp"
#include "SubtitleLibrary.hpp"
#include <atomic>
#include <blackout/RetailGameState.hpp>
#include <optional>

namespace subtitles
{
    class SubtitlePlayback
    {
    public:
        static SubtitlePlayback& instance();
        bool publish(const blackout::ModAPI& api, const char* directory);
        std::array<Caption, 2> current();
        void release();

        void invalidate()
        {
            m_Dirty = true;
        }

    private:
        struct Channel
        {
            std::uint32_t Voice{};
            blackout::GPointer<retail::World> World;
            unsigned Level{};
            float Start{};
            unsigned Bank{}, Index{};
        };

        void refresh();
        const Clip* find(unsigned bank, unsigned index);
        void bound(X86Context& cpu, std::uint32_t caller, std::uint32_t voice);
        blackout::GuestFunction m_BindVoice{}, m_StopVoice{};
        std::optional<SubtitleLibrary> m_Translation;
        std::atomic<bool> m_Dirty{ true };
        std::filesystem::path m_SelectedFile;
        std::string m_Language, m_PrimaryLanguage;
        void start(blackout::GPointer<SpeechBank> bank, blackout::GPointer<SpeechEntry> entry, std::uint32_t voice, bool shared);
        void stop(std::uint32_t voice);
        std::array<Channel, 2> m_Channels{};
        const blackout::ModAPI* m_API{};
        std::filesystem::path m_Directory;
        std::optional<SubtitleLibrary> m_Library;
    };
}
