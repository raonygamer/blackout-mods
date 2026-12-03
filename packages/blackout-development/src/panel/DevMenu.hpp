#pragma once
#include "ActionList.hpp"
#include "AreaPanel.hpp"
#include "EnemyPages.hpp"
#include "MenuSheet.hpp"
#include <atomic>
#include <blackout/DevelopmentTools.hpp>
#include <blackout/HUDPanels.hpp>
#include <blackout/ServiceRef.hpp>

namespace development
{
    // F7: the tabbed developer menu.
    class DevMenu
    {
    public:
        static bool publish(const blackout::ModAPI& api);
        static void release();
        static void requestSpawn(); // from the input thread, done at the next draw

    private:
        enum Tab : std::size_t
        {
            Camera,
            Player,
            Enemies,
            Spawn,
            World,
            TabCount
        };

        static DevMenu s_Instance;
        const blackout::ModAPI* m_API{};
        blackout::ServiceRef<blackout::HUDPanels> m_Panels;
        blackout::ServiceRef<blackout::HUDTabPanels> m_Tabs;
        const blackout::ServiceDirectory* m_Directory{};
        std::array<blackout::PanelState, TabCount> m_States{};
        std::size_t m_Tab{};
        std::atomic<bool> m_SpawnRequested{};
        MenuSheet m_Sheet;
        ActionList m_Actions;
        AreaPanel m_Areas;
        EnemyPages m_Enemies;
        std::vector<const char*> m_Pickups;
        std::size_t m_Kind{};
        unsigned m_Variant{};
        static bool visible();
        static void draw(const blackout::HUDCanvas& canvas);
        void show(const blackout::HUDCanvas&, const blackout::PickupView&);
        void camera(bool ready);
        void player(bool ready);
        void pickups(const blackout::PickupView&, bool ready);
        void world(bool ready);
        const char* status(const EnemySnapshot&, const blackout::PickupView&, bool ready);
        char m_Status[192]{};
    };
}
