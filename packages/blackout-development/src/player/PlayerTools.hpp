#pragma once
#include "game/ActorLayout.hpp"
#include <atomic>
#include <blackout/ModAPI.hpp>
#include <mutex>

namespace development
{
    struct PlayerView
    {
        bool Present{};
        float Health{}, MaximumHealth{};
        std::array<float, 3> Position{};
    };

    // Invulnerability, ammunition, health and travel for the player. Guest access stays on the game thread.
    class PlayerTools
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static void update(bool gameplay);
        static void clear();
        static bool available();
        static PlayerView view();

        static bool invulnerable();
        static void setInvulnerable(bool enabled);
        static bool endlessAmmunition();
        static void setEndlessAmmunition(bool enabled);
        static void heal();
        static void travelToCamera();

    private:
        static PlayerTools s_Instance;
        bool m_Available{};
        std::atomic<bool> m_Invulnerable{}, m_Ammunition{}, m_Heal{}, m_Travel{};
        bool m_Protecting{};
        std::uint32_t m_Slot{};
        std::int16_t m_Held{};
        float m_MaximumHealth{};
        std::mutex m_Mutex;
        PlayerView m_View;
        void protect(Actor& player);
        void supply(Actor& player);
    };
}
