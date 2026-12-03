#pragma once
#include "ActionList.hpp"
#include "AreaPanel.hpp"
#include <blackout/DevelopmentTools.hpp>
#include <blackout/HUDPanels.hpp>
#include <blackout/ServiceRef.hpp>

namespace development
{
    class ToolPanel
    {
    public:
        static bool publish(const blackout::ModAPI& api);
        static void release();

    private:
        static ToolPanel s_Instance;
        const blackout::ModAPI* m_API{};
        blackout::ServiceRef<blackout::HUDPanels> m_Panels;
        const blackout::ServiceDirectory* m_Directory{};
        blackout::PanelState m_State{};
        ActionList m_Actions;
        std::vector<blackout::PanelRow> m_Rows;
        std::vector<const char*> m_Pickups;
        AreaPanel m_Areas;
        std::size_t m_Kind{};
        unsigned m_Variant{};
        static bool visible();
        static void draw(const blackout::HUDCanvas& canvas);
        void show(const blackout::HUDCanvas&, const blackout::PickupView&);
    };
}
