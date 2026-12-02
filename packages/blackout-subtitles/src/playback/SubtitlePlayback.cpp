#include "SubtitlePlayback.hpp"
#include <blackout/Context.hpp>
#include <blackout/I18N.hpp>
#include <blackout/ServiceRef.hpp>

namespace subtitles
{
    SubtitlePlayback& SubtitlePlayback::instance()
    {
        static SubtitlePlayback s_Playback;
        return s_Playback;
    }

    void SubtitlePlayback::refresh()
    {
        if (!m_Dirty.exchange(false))
            return;
        blackout::ServiceRef<blackout::I18N> locale(*m_API, blackout::I18NService);
        const auto language = locale ? locale->selected() : "en";
        const auto file = locale ? std::filesystem::u8path(locale->resource("blackout-subtitles/dialogue", blackout::LocalizationDomain::Interface)) : std::filesystem::path{};
        const auto base = m_Directory / "assets" / "subtitles.en_US.json";
        const bool external = !file.empty() && file.lexically_normal() != base.lexically_normal();
        if (m_Library && language == m_Language && file == m_SelectedFile)
            return;
        if (!m_Library || language != m_Language)
            m_Library.emplace(*m_API, base, language);
        m_Language = language;
        m_SelectedFile = file;
        m_Translation.reset();
        if (external)
            m_Translation.emplace(*m_API, file, language);
    }

    const Clip* SubtitlePlayback::find(unsigned bank, unsigned index)
    {
        if (m_Translation)
            if (auto clip = m_Translation->find(bank, index); clip && !clip->Cues.empty())
                return clip;
        return m_Library->find(bank, index);
    }

    void SubtitlePlayback::start(blackout::GPointer<SpeechBank> bank, blackout::GPointer<SpeechEntry> entry, std::uint32_t voice, bool shared)
    {
        auto& channel = m_Channels[shared];
        channel = {};
        auto game = *retail::Game::Current;
        auto world = *retail::World::Current;
        if (!bank || !entry || !voice || !game || !world || !bank->Entries || entry < bank->Entries)
            return;
        auto distance = entry.address() - bank->Entries.address();
        if (distance % sizeof(SpeechEntry))
            return;
        auto index = distance / static_cast<std::uint32_t>(sizeof(SpeechEntry));
        if (index >= bank->Count)
            return;
        if (!shared && (game->Level >= SubtitleLibrary::SharedBank || *SpeechBank::MissionBankSelection > 1))
            return;
        channel = { voice, world, game->Level, world->Time, shared ? SubtitleLibrary::SharedBank : game->Level, index };
    }

    void SubtitlePlayback::stop(std::uint32_t voice)
    {
        for (auto& channel : m_Channels)
            if (channel.Voice == voice)
                channel = {};
    }

    std::array<Caption, 2> SubtitlePlayback::current()
    {
        refresh();
        std::array<Caption, 2> captions{};
        auto game = *retail::Game::Current;
        auto world = *retail::World::Current;
        for (std::size_t i = 0; i < m_Channels.size(); ++i)
        {
            auto& channel = m_Channels[i];
            if (!channel.Voice)
                continue;
            if (!game || !world || world != channel.World || game->Level != channel.Level || game->inFrontend())
            {
                channel = {};
                continue;
            }
            const auto* active = find(channel.Bank, channel.Index);
            if (!active)
            {
                channel = {};
                continue;
            }
            const auto& clip = *active;
            int elapsed = static_cast<int>((world->Time - channel.Start) * 1000);
            if (elapsed < 0 || clip.Cues.empty() || elapsed >= clip.Cues.back().End)
            {
                channel = {};
                continue;
            }
            for (const auto& cue : clip.Cues)
            {
                if (elapsed >= cue.Start && elapsed < cue.End)
                {
                    const auto* speaker = &clip.Speaker;
                    if (speaker->empty() && m_Translation)
                        if (const auto* original = m_Library->find(channel.Bank, channel.Index))
                            speaker = &original->Speaker;
                    captions[i] = { &cue, speaker, elapsed };
                    break;
                }
            }
        }
        return captions;
    }

    void SubtitlePlayback::bound(X86Context& cpu, std::uint32_t caller, std::uint32_t voice)
    {
        if (caller == VoiceBindFrame::MissionReturn)
        {
            blackout::GPointer<MissionSpeech> speech(cpu.ebx);
            if (speech && speech->Slot)
                start(speech->Bank, speech->Slot->Entry, voice, false);
        }
        else if (caller == VoiceBindFrame::EnemyReturn)
        {
            blackout::GPointer<EnemySpeech> speech(cpu.ebp);
            if (speech)
                start(speech->Bank, speech->Entry, voice, true);
        }
    }

    void SubtitlePlayback::release()
    {
        m_Channels = {};
        m_Library.reset();
        m_Translation.reset();
        m_SelectedFile.clear();
        m_Language.clear();
        m_Dirty = true;
    }

    bool SubtitlePlayback::publish(const blackout::ModAPI& api, const char* directory)
    {
        if (!blackout::bindGuestMemory(api))
            return false;
        m_API = &api;
        m_Directory = std::filesystem::u8path(directory);
        refresh();
        static constexpr Provider s_Provider{
            []
        {
            return instance().current();
        },
            [](X86Context& cpu, std::uint8_t*)
        {
            instance().bound(cpu, VoiceBindFrame::MissionReturn, cpu.eax);
        },
            [](X86Context& cpu, std::uint8_t*)
        {
            instance().bound(cpu, VoiceBindFrame::EnemyReturn, cpu.eax);
        },
            [](X86Context& cpu, std::uint8_t*)
        {
            blackout::GPointer<StopVoiceFrame> frame(cpu.esp);
            if (frame)
                instance().stop(frame->Voice);
        }
        };
        static constexpr blackout::LanguageObserver s_Changes{ [](const char*)
        {
            instance().invalidate();
        } };
        return api.registerHook(VoiceBindFrame::Function, [](X86Context* cpu, std::uint8_t* base)
        {
            const auto frame = *blackout::GPointer<const VoiceBindFrame>(cpu->esp);
            auto& self = instance();
            self.m_BindVoice(cpu, base);
            self.bound(*cpu, frame.ReturnAddress, frame.Voice);
        }, &m_BindVoice) &&
               api.registerHook(StopVoiceFrame::Function, [](X86Context* cpu, std::uint8_t* base)
        {
            auto& self = instance();
            self.stop(blackout::GPointer<const StopVoiceFrame>(cpu->esp)->Voice);
            self.m_StopVoice(cpu, base);
        }, &m_StopVoice) &&
               s_Changes.publish(api) && api.publishService("hud.subtitles.1", &s_Provider);
    }
}
