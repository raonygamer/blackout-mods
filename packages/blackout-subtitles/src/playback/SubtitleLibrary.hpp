#pragma once
#include <blackout/ModAPI.hpp>
#include <blackout/SubtitleProvider.hpp>
#include <filesystem>
#include <unordered_map>

namespace subtitles
{
    struct Clip
    {
        std::string Speaker;
        std::vector<Cue> Cues;
    };

    class SubtitleLibrary
    {
    public:
        static constexpr unsigned SharedBank = 9;
        SubtitleLibrary(const blackout::ModAPI& api, const std::filesystem::path& filename, const std::string& language);
        const Clip* find(unsigned bank, unsigned index) const;

    private:
        std::array<std::unordered_map<unsigned, Clip>, SharedBank + 1> m_Banks;
    };
}
