#pragma once
#include <blackout/DiscFiles.hpp>
#include <blackout/GPointer.hpp>
#include <blackout/Padding.hpp>
#include <map>
#include <mutex>
#include <string>
namespace development
{
    class WeaponStream
    {
    public:
        static bool initialize(const blackout::ModAPI& api);

    private:
        // US retail queue at 0x1F37E0 selects EDX[EAX], copies ECX to Path,
        // initializes the remaining fields and marks the record ready.
        struct Record
        {
            blackout::Padding<0x10> Header;
            char Path[256];
            blackout::Padding<0x2C> Fields;
        };
        static_assert(offsetof(Record, Path) == 0x10 && sizeof(Record) == 0x13C);
        static constexpr std::uint32_t s_QueueFile = 0x001F37E0;
        static WeaponStream s_Instance;
        const blackout::ModAPI* m_API{};
        const blackout::DiscFiles* m_Disc{};
        blackout::GuestFunction m_Queue{};
        std::mutex m_Mutex;
        std::map<std::string, std::string, std::less<>> m_Redirects;
        std::string find(const std::string& relative, std::size_t file) const;
        bool redirect(const char* path, char (&destination)[256]);
        static void queue(X86Context* cpu, std::uint8_t* base);
    };
}
