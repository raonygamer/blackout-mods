#include "SubtitleLibrary.hpp"
#include "json.hpp"
#include <charconv>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <optional>
#include <sstream>

namespace subtitles
{
    namespace
    {
        // The original small HUD font has ASCII punctuation.
        std::string hudText(std::string text)
        {
            for (const auto& [from, to] : { std::pair{ "’", "'" }, { "—", "-" }, { "…", "..." } })
            {
                size_t pos;
                while ((pos = text.find(from)) != std::string::npos) text.replace(pos, std::strlen(from), to);
            }
            return text;
        }

        std::string speakerLabel(const nlohmann::json& item)
        {
            for (const char* key : { "speaker", "speaker_callsign" })
            {
                auto field = item.find(key);
                if (field == item.end() || !field->is_string())
                    continue;
                const auto& value = field->get_ref<const std::string&>();
                if (value.find_first_not_of(" \t\r\n") != std::string::npos)
                    return hudText(value);
            }
            return {};
        }

        Clip readClip(const nlohmann::json& item, const std::string& language)
        {
            Clip clip{ speakerLabel(item), {} };
            const auto& tracks = item.at("tracks");
            auto track = tracks.find(language);
            if (track == tracks.end())
                track = tracks.find(language.substr(0, language.find('-')));
            if (track == tracks.end())
                track = tracks.find("en");
            if (track == tracks.end())
                return {};
            for (const auto& data : track->at("cues"))
            {
                Cue cue{ data.at("start_ms"), data.at("end_ms"), {} };
                if (auto words = data.find("words"); words != data.end())
                    for (const auto& w : *words)
                        cue.Words.push_back({ w.at("start_ms"), w.at("end_ms"), hudText(w.at("text")) });
                if (cue.Words.empty())
                {
                    std::istringstream text(hudText(data.at("text")));
                    for (std::string word; text >> word;) cue.Words.push_back({ -1, -1, word });
                }
                clip.Cues.push_back(std::move(cue));
            }
            return clip;
        }

        std::optional<unsigned> clipIndex(const nlohmann::json& item, std::string_view prefix, unsigned position)
        {
            const auto id = item.find("id");
            if (id == item.end())
                return position;
            const auto* text = id->get_ptr<const std::string*>();
            if (!text)
                return position;
            const bool missionID = text->size() >= 4 && (*text)[0] == 'm' && (*text)[1] >= '0' && (*text)[1] <= '9' && (*text)[2] >= '0' && (*text)[2] <= '9' && (*text)[3] == '-';
            if (!missionID && !text->starts_with("g-"))
                return position;
            if (!text->starts_with(prefix))
                return {};
            unsigned index{};
            const char* end = text->data() + text->size();
            const auto parsed = std::from_chars(text->data() + prefix.size(), end, index);
            if (parsed.ec != std::errc{} || parsed.ptr != end)
                return {};
            return index;
        }

    }

    SubtitleLibrary::SubtitleLibrary(const blackout::ModAPI& api, const std::filesystem::path& filename, const std::string& language)
    {
        try
        {
            std::ifstream file(filename, std::ios::binary);
            auto pack = nlohmann::json::parse(file);
            if (pack.at("format") != "black-subtitles" || pack.at("version") != 1)
                throw std::runtime_error("unsupported subtitle format");
            for (unsigned i = 0; i <= SharedBank; ++i)
            {
                char path[64];
                std::snprintf(path, sizeof(path), "/levels/level_%02u/spch_EN.bks", i);
                const auto& groups = pack.at("banks");
                const char* key = i == SharedBank ? "/levels/global/Speech.bks" : path;
                if (!groups.contains(key))
                    continue;
                const auto& clips = groups.at(key).at("clips");
                char missionPrefix[12];
                std::snprintf(missionPrefix, sizeof(missionPrefix), "m%02u-", i);
                const auto prefix = i == SharedBank ? "g-" : missionPrefix;
                unsigned position{};
                auto& bank = m_Banks[i];
                bank.reserve(clips.size());
                for (const auto& item : clips)
                {
                    const auto index = clipIndex(item, prefix, position++);
                    if (!index)
                        continue;
                    try
                    {
                        auto clip = readClip(item, language);
                        if (!clip.Cues.empty())
                            bank.try_emplace(*index, std::move(clip));
                    }
                    catch (const nlohmann::json::exception& error)
                    {
                        api.log((std::string(key) + " clip " + std::to_string(*index) + ": " + error.what()).c_str());
                    }
                }
            }
        }
        catch (const std::exception& e)
        {
            api.log(e.what());
            m_Banks = {};
        }
    }

    const Clip* SubtitleLibrary::find(unsigned bank, unsigned index) const
    {
        if (bank >= m_Banks.size())
            return nullptr;
        const auto found = m_Banks[bank].find(index);
        return found == m_Banks[bank].end() ? nullptr : &found->second;
    }
}
