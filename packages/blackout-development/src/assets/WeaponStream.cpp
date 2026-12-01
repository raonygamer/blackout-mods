#include "WeaponStream.hpp"
#include <blackout/Context.hpp>
#include <blackout/ServiceRef.hpp>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace development
{
    WeaponStream WeaponStream::s_Instance;

    std::string WeaponStream::find(const std::string& relative, std::size_t file) const
    {
        if (m_Disc->contains(relative.c_str()))
            return {};
        auto name = relative.substr(file);
        // The P90's first-person asset is named BG1_P95 on disc.
        if (name.starts_with("bg1_p90."))
            name.replace(0, 7, "bg1_p95");
        for (unsigned level : { 0u, 1u, 3u, 4u, 5u, 6u, 7u, 8u })
        {
            char directory[32];
            std::snprintf(directory, sizeof(directory), "levels\\level_%02u\\fpguns\\", level);
            auto candidate = directory + name;
            if (m_Disc->contains(candidate.c_str()))
                return candidate;
        }
        return {};
    }

    bool WeaponStream::redirect(const char* path, char (&destination)[256])
    {
        if (!path)
            return {};
        // The retail queue accepts a terminated filename. Ignore longer, unrelated requests.
        const auto size = strnlen(path, 256);
        if (size == 256)
            return {};
        std::string key(path, size);
        for (auto& c : key)
            c = c == '/' ? '\\' : char(std::tolower(static_cast<unsigned char>(c)));
        constexpr std::string_view folder = "\\fpguns\\";
        const auto level = key.find("levels\\level_");
        const auto gun = key.find(folder, level);
        if (gun == key.npos || (!key.ends_with(".db") && !key.ends_with(".wdd")))
            return {};

        std::lock_guard lock(m_Mutex);
        auto [it, inserted] = m_Redirects.try_emplace(key);
        auto& replacement = it->second;
        if (inserted)
        {
            const auto relative = find(key.substr(level), gun + folder.size() - level);
            if (!relative.empty() && level + relative.size() < sizeof(destination))
            {
                replacement.assign(path, level).append(relative);
                m_API->log(("debug weapon stream: " + key + " -> " + replacement).c_str());
            }
        }
        if (replacement.empty())
            return false;
        std::memcpy(destination, replacement.c_str(), replacement.size() + 1);
        return true;
    }

    void WeaponStream::queue(X86Context* cpu, std::uint8_t* base)
    {
        auto& self = s_Instance;
        auto record = blackout::GPointer<Record>(cpu->edx) + cpu->eax;
        if (self.redirect(blackout::GPointer<const char>(cpu->ecx).resolve(), record->Path))
            cpu->ecx = record.address() + offsetof(Record, Path);
        self.m_Queue(cpu, base);
    }

    bool WeaponStream::initialize(const blackout::ModAPI& api)
    {
        blackout::ServiceRef<blackout::DiscFiles> files(api, blackout::DiscFilesService);
        if (!files || !blackout::bindGuestMemory(api))
            return false;
        auto& self = s_Instance;
        self.m_API = &api;
        self.m_Disc = &*files;
        return api.registerHook(s_QueueFile, queue, &self.m_Queue) != 0;
    }
}
