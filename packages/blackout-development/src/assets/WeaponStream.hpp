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
        struct StreamRecord
        {
            blackout::Padding<0x10> Header;
            char Path[256];
            blackout::Padding<0x2C> Fields;
        };

        static_assert(offsetof(StreamRecord, Path) == 0x10 && sizeof(StreamRecord) == 0x13C);

        struct StreamTable
        {
            static const blackout::GPointer<blackout::GPointer<StreamTable>> Current;
            StreamRecord Records[10];
            static StreamRecord* forPath(blackout::GPointer<char> path);
        };

        struct FileOpen
        {
            std::uint32_t ReturnAddress;
            blackout::GPointer<char> Path;
            std::uint32_t Mode;
        };

        // Both US retail streaming jobs pass the record's filename to the same file open.
        static constexpr std::uint32_t s_OpenFile = 0x000C2C50;
        static WeaponStream s_Instance;
        const blackout::ModAPI* m_API{};
        blackout::GuestFunction m_Open{};
        std::mutex m_Mutex;
        std::map<std::string, std::string, std::less<>> m_Donors;
        static std::string findDonor(const blackout::DiscFiles& disc, const std::string& stem, std::size_t file);
        void resolve(StreamRecord& record);
        static void open(X86Context* cpu, std::uint8_t* base);
    };
}
