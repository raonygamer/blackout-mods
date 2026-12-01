#pragma once
#include <blackout/ModAPI.hpp>
#include <filesystem>

namespace gameplay
{
    class BlackOps
    {
    public:
        static void release();
        static bool publish(const blackout::ModAPI& api, const char* directory);

    private:
        static BlackOps s_Instance;
        std::filesystem::path m_Preference;
        const blackout::ModAPI* m_API{};
        blackout::ServiceLease m_UI{};
        bool m_Rifle = true;
        blackout::GuestFunction m_StartMission{};
        blackout::GuestFunction m_LoadWeapon{};
        void startMission(X86Context& cpu, std::uint8_t* base);
        void loadWeapon(X86Context& cpu, std::uint8_t* base);
        void toggle();
    };
}
