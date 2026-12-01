#include "WeaponStream.hpp"
#include <blackout/Context.hpp>
#include <blackout/ServiceRef.hpp>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace development
{
    WeaponStream WeaponStream::s_Instance;
    const blackout::GPointer<blackout::GPointer<WeaponStream::StreamTable>> WeaponStream::StreamTable::Current{ 0x002D45D8 };

    WeaponStream::StreamRecord* WeaponStream::StreamTable::forPath(blackout::GPointer<char> path)
    {
        const auto table = *Current;
        if (!table || path.address() < table.address())
            return nullptr;
        const auto offset = path.address() - table.address();
        if (offset >= sizeof(StreamTable) || offset % sizeof(StreamRecord) != offsetof(StreamRecord, Path))
            return nullptr;
        return &table->Records[offset / sizeof(StreamRecord)];
    }

    std::string WeaponStream::findDonor(const blackout::DiscFiles& disc, const std::string& stem, std::size_t file)
    {
        const auto complete = [&](const std::string& candidate)
        {
            return disc.contains((candidate + ".db").c_str()) && disc.contains((candidate + ".wdd").c_str());
        };
        if (complete(stem))
            return {};
        const auto name = stem.substr(file);
        for (unsigned level : { 0u, 1u, 3u, 4u, 5u, 6u, 7u, 8u })
        {
            char directory[32];
            std::snprintf(directory, sizeof(directory), "levels\\level_%02u\\fpguns\\", level);
            auto candidate = directory + name;
            if (complete(candidate))
                return candidate;
        }
        return {};
    }

    void WeaponStream::resolve(StreamRecord& record)
    {
        const auto length = strnlen(record.Path, sizeof(record.Path));
        if (length == sizeof(record.Path))
            return;
        std::string key(record.Path, length);
        for (auto& ch : key)
            ch = ch == '/' ? '\\' : char(std::tolower(static_cast<unsigned char>(ch)));
        const auto ext = key.rfind('.');
        if (ext == key.npos || (key.compare(ext, key.npos, ".db") && key.compare(ext, key.npos, ".wdd")))
            return;
        constexpr std::string_view prefix = "levels\\level_", folder = "\\fpguns\\";
        const auto level = key.find(prefix);
        if (level == key.npos)
            return;
        const auto digits = level + prefix.size(), gun = digits + 2, file = gun + folder.size();
        if (file >= ext || !std::isdigit(static_cast<unsigned char>(key[digits])) || !std::isdigit(static_cast<unsigned char>(key[digits + 1])) ||
            key.compare(gun, folder.size(), folder) || key.find('\\', file) != key.npos)
            return;

        const auto stem = key.substr(level, ext - level);
        std::lock_guard lock(m_Mutex);
        auto donor = m_Donors.find(stem);
        if (donor == m_Donors.end())
        {
            blackout::ServiceRef<blackout::DiscFiles> files(*m_API, blackout::DiscFilesService);
            if (!files)
                return;
            donor = m_Donors.emplace(stem, findDonor(*files, stem, file - level)).first;
        }
        if (donor->second.empty())
            return;
        const auto replacement = donor->second + key.substr(ext);
        if (level + replacement.size() >= sizeof(record.Path))
            return;
        std::memcpy(record.Path + level, replacement.c_str(), replacement.size() + 1);
        m_API->log(("debug weapon stream: " + key + " -> " + record.Path).c_str());
    }

    void WeaponStream::open(X86Context* cpu, std::uint8_t* base)
    {
        auto& self = s_Instance;
        const auto& call = *blackout::GPointer<const FileOpen>(cpu->esp);
        if (auto record = StreamTable::forPath(call.Path))
            self.resolve(*record);
        self.m_Open(cpu, base);
    }

    bool WeaponStream::initialize(const blackout::ModAPI& api)
    {
        if (!api.ImageSHA1 || std::string_view(api.ImageSHA1) != "c5bfed25449c8212d7a976f15246e87ead57713f")
            return true;
        blackout::ServiceRef<blackout::DiscFiles> files(api, blackout::DiscFilesService);
        if (!files || !blackout::bindGuestMemory(api))
            return false;
        auto& self = s_Instance;
        self.m_API = &api;
        self.m_Donors.clear();
        return api.registerHook(s_OpenFile, open, &self.m_Open) != 0;
    }
}
