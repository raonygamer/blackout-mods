#include "ToolPanel.hpp"
#include "debug/FreeCamera.hpp"
#include "debug/PickupCatalog.hpp"
#include <algorithm>
#include <array>
#include <blackout/ServiceRef.hpp>
#include <cstdio>

namespace development
{
    ToolPanel ToolPanel::s_Instance;

    namespace
    {
        constexpr std::array s_Categories{ "Health", "Ammunition", "Weapons", "Objective items", "Suppressors" };
        constexpr const char* s_FlightHelp = "WASD + mouse to fly. Space/Ctrl move vertically. Shift moves four times faster.";
        constexpr const char* s_PickupHelp = "Spawns three units ahead of the camera. A full pool recycles a pickup.";
    }

    bool ToolPanel::publish(const blackout::ModAPI& api)
    {
        auto& self = s_Instance;
        self.m_API = &api;
        blackout::ServiceRef<blackout::ServiceDirectory> dir(api, blackout::ServiceDirectoryService);
        if (!dir)
            return false;
        self.m_Directory = &*dir;
        self.m_Panels = api.acquireService(blackout::HUDPanelsService);
        static constexpr blackout::HUDLayer s_Layer{ visible, draw };
        if (self.m_Panels.Interface && api.publishService("hud.layer.blackout-development", &s_Layer))
            return true;
        release();
        return false;
    }

    void ToolPanel::release()
    {
        auto& self = s_Instance;
        if (self.m_Panels.Token)
            self.m_API->releaseService(self.m_Panels);
        self.m_Panels = {};
    }

    bool ToolPanel::visible()
    {
        const bool panel = FreeCamera::panelOpen();
        if (!panel)
            s_Instance.m_State = {};
        return panel || FreeCamera::flying();
    }

    void ToolPanel::draw(const blackout::HUDCanvas& canvas)
    {
        auto& self = s_Instance;
        if (!FreeCamera::panelOpen())
        {
            static_cast<const blackout::HUDPanels*>(self.m_Panels.Interface)->notice(canvas, "F6: return to player   |   F7: debug menu", s_FlightHelp);
            return;
        }
        PickupCatalog::visit(static_cast<unsigned>(self.m_Kind), const_cast<blackout::HUDCanvas*>(&canvas), [](void* context, const blackout::PickupView& view)
        {
            s_Instance.show(*static_cast<const blackout::HUDCanvas*>(context), view);
        });
    }

    void ToolPanel::show(const blackout::HUDCanvas& canvas, const blackout::PickupView& pickups)
    {
        using enum blackout::PanelControl;
        const bool ready = FreeCamera::current() != 0;
        const float speed = FreeCamera::speed();
        char value[24], status[160];
        std::snprintf(value, sizeof(value), "%.1f", speed);
        m_Rows.clear();
        m_Rows.push_back({ "Fly camera (F6)", FreeCamera::flying() ? "ON" : "OFF", s_FlightHelp, Action, ready });
        m_Rows.push_back({ "Flight speed", value, s_FlightHelp, Slider, ready, (speed - .5f) / 79.5f });
        m_Actions.append(*m_API, *m_Directory, m_Rows, ready);
        const auto areaRow = m_Rows.size();
        m_Areas.append(m_Rows, ready);
        const auto pickupRow = m_Rows.size();
        m_Rows.push_back({ "Pickup category", s_Categories[m_Kind], s_PickupHelp, Choice, true, 0, s_Categories.data(), s_Categories.size(), m_Kind });
        m_Pickups.clear();
        std::size_t selected = 0;
        for (std::size_t i = 0; i < pickups.Count; ++i)
        {
            m_Pickups.push_back(pickups.Choices[i].Label);
            if (pickups.Choices[i].Variant == m_Variant)
                selected = i;
        }
        if (pickups.Count)
            m_Variant = pickups.Choices[selected].Variant;
        const bool spawn = ready && pickups.Count && !pickups.Pending;
        m_Rows.push_back({ "Pickup", pickups.Count ? m_Pickups[selected] : "No pickup loaded", s_PickupHelp, Choice, spawn, 0, m_Pickups.data(), m_Pickups.size(), selected });
        m_Rows.push_back({ "Spawn pickup in front of camera", nullptr, s_PickupHelp, Action, spawn });
        const char* feedback = pickups.Result == 1 ? "Pickup spawned." : pickups.Result == -1 ? "Pickup unavailable."
                                                                     : pickups.Result == -2   ? "The game could not allocate or recycle a pickup."
                                                                                              : "";
        if (*feedback || !m_Areas.status(status, sizeof(status)))
            std::snprintf(status, sizeof(status), "%zu pickups available in this level. %s", pickups.Count, feedback);
        const blackout::PanelView view{ "Debug tools (F7)", m_Rows.data(), m_Rows.size(), ready ? status : "Controls become available during gameplay." };
        const auto result = static_cast<const blackout::HUDPanels*>(m_Panels.Interface)->draw(canvas, view, m_State);
        using enum blackout::PanelEvent;
        if (result.Event == None)
            return;
        if (result.Event == Close)
        {
            FreeCamera::setPanel(false);
            return;
        }
        if (result.Row == 0 && result.Event == Activate)
            FreeCamera::setFlying(!FreeCamera::flying());
        else if (result.Row == 1 && result.Event == SetFraction)
            FreeCamera::setSpeed(.5f + 79.5f * result.Fraction);
        else if (result.Row >= 2 && result.Row < areaRow)
        {
            if (m_Actions.apply(*m_API, result.Row - 2, result))
            {
                FreeCamera::setFlying(false);
                FreeCamera::setPanel(false);
            }
        }
        else if (result.Row >= areaRow && result.Row < pickupRow && m_Areas.apply(result, result.Row - areaRow))
        {
            FreeCamera::setFlying(false);
            FreeCamera::setPanel(false);
        }
        else if (result.Row == pickupRow && result.Event == Select)
        {
            m_Kind = result.Choice;
            m_Variant = 0;
        }
        else if (result.Row == pickupRow + 1 && result.Event == Select && result.Choice < pickups.Count)
            m_Variant = pickups.Choices[result.Choice].Variant;
        else if (result.Row == pickupRow + 2 && result.Event == Activate)
            PickupCatalog::request(static_cast<unsigned>(m_Kind), m_Variant, pickups.Generation);
    }
}
