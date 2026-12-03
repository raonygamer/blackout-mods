#pragma once
#include <blackout/ModAPI.hpp>
#include <blackout/OptionScreen.hpp>
#include <blackout/ServiceRef.hpp>

namespace gameplay
{
    class BlackOps
    {
    public:
        static void release();
        static bool publish(const blackout::ModAPI& api, const char* directory);

    private:
        enum LoadoutRow : std::size_t
        {
            Rifle,
            Continue,
            RowCount
        };

        static BlackOps s_Instance;
        void readPreference(const char* directory);
        bool savePreference(bool enabled) const;
        const blackout::ModAPI* m_API{};
        blackout::ServiceRef<blackout::NativeOptions> m_UI;
        bool m_Rifle = true;
        blackout::GuestFunction m_StartMission{};
        blackout::GuestFunction m_LoadWeapon{};
        void startMission(X86Context& cpu, std::uint8_t* base);
        void loadWeapon(X86Context& cpu, std::uint8_t* base);
        void toggle();
    };
}
