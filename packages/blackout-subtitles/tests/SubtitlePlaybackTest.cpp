#include "playback/SubtitlePlayback.hpp"
#include <blackout/Context.hpp>
#include <cassert>
#include <fstream>

namespace
{
    blackout::GuestFunction s_Bind{}, s_Stop{};
}

int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    std::filesystem::path directory(argv[1]);
    if (!std::filesystem::is_directory(directory) || !std::filesystem::is_empty(directory))
        return 2;
    std::filesystem::create_directories(directory / "assets");
    std::ofstream(directory / "assets" / "subtitles.en_US.json") << R"({"format":"black-subtitles","version":1,"banks":{
"/levels/level_00/spch_EN.bks":{"clips":[{"speaker":"Kellar","tracks":{"en":{"cues":[{"start_ms":0,"end_ms":500,"words":[{"start_ms":0,"end_ms":500,"text":"Hold"}]}]}}}]},
"/levels/global/Speech.bks":{"clips":[{"speaker_callsign":"Two-one","tracks":{"en":{"cues":[{"start_ms":0,"end_ms":600,"text":"Cover me","words":[]}]}}}]}}})";
    std::vector<std::uint8_t> memory(0x300000);
    blackout::ModAPI api{};
    api.Size = sizeof(api);
    api.Version = blackout::APIVersion;
    api.GuestBase = memory.data();
    api.Log = [](const char*)
    {
        assert(false);
    };
    api.RegisterHook = [](void*, std::uint32_t address, blackout::GuestFunction hook, blackout::GuestFunction* original) -> blackout::Handle
    {
        *original = [](X86Context* cpu, std::uint8_t*)
        {
            cpu->esp += 12;
            cpu->eax = 0;
        };
        if (address == subtitles::VoiceBindFrame::Function)
            s_Bind = hook;
        else if (address == subtitles::StopVoiceFrame::Function)
            s_Stop = hook;
        else
            return 0;
        return 1;
    };
    api.ID = "blackout-subtitles";
    api.AcquireService = [](const char*) -> blackout::ServiceLease
    {
        return {};
    };
    api.PublishService = [](void*, const char* name, const void* provider)
    {
        return true;
    };
    auto& playback = subtitles::SubtitlePlayback::instance();
    assert(playback.publish(api, argv[1]));
    *retail::Game::Current = blackout::GPointer<retail::Game>(0x10000);
    *retail::World::Current = blackout::GPointer<retail::World>(0x40000);
    blackout::GPointer<subtitles::SpeechBank> bank(0x5000);
    bank->Count = 1;
    bank->Entries = blackout::GPointer<subtitles::SpeechEntry>(0x6000);
    blackout::GPointer<subtitles::MissionSpeech> mission(0x1000);
    mission->Bank = bank;
    mission->Slot = blackout::GPointer<subtitles::SpeechSlot>(0x2000);
    mission->Slot->Entry = bank->Entries;
    X86Context cpu{};
    cpu.ebx = mission.address();
    blackout::GPointer<subtitles::VoiceBindFrame> frame(0x8000);
    cpu.esp = frame.address();
    *frame = { subtitles::VoiceBindFrame::MissionReturn, 1 };
    s_Bind(&cpu, memory.data());
    blackout::GPointer<subtitles::EnemySpeech> enemy(0x7000);
    enemy->Bank = bank;
    enemy->Entry = bank->Entries;
    cpu.ebp = enemy.address();
    cpu.esp = frame.address();
    *frame = { subtitles::VoiceBindFrame::EnemyReturn, 2 };
    s_Bind(&cpu, memory.data());
    auto captions = playback.current();
    assert(*captions[0].Speaker == "Kellar" && *captions[1].Speaker == "Two-one");
    assert(captions[0].ActiveCue->Words[0].Text == "Hold" && captions[1].ActiveCue->Words.size() == 2);
    blackout::GPointer<subtitles::StopVoiceFrame> stop(0x8000);
    stop->Voice = 2;
    cpu.esp = stop.address();
    s_Stop(&cpu, memory.data());
    assert(!playback.current()[1].ActiveCue);
    (*retail::World::Current)->Time = 0.55f;
    assert(!playback.current()[0].ActiveCue);
}
