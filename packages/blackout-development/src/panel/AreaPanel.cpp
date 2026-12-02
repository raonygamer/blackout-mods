#include "AreaPanel.hpp"
#include <algorithm>
#include <cstdio>

namespace development
{
    void AreaPanel::append(std::vector<blackout::PanelRow>& rows, bool ready)
    {
        using enum blackout::PanelControl;
        const auto area = MissionAreas::current(m_Position);
        if (m_Area != area)
        {
            if (area.World != m_Area.World || area.Level != m_Area.Level || area.Current != m_Area.Current || area.Count != m_Area.Count)
                m_ChosenUnit = area.Current ? area.Current - 1 : 0;
            m_Area = area;
            m_UnitLabels.clear();
            m_UnitNames.clear();
            for (unsigned unit = 1; unit <= area.Count; ++unit)
                m_UnitNames.push_back("Unit " + std::to_string(unit) + (unit == area.Current ? " (current)" : std::ranges::find(area.Resident, int(unit)) != area.Resident.end() ? " (loaded)"
                                                                                                                                                                                 : ""));
            for (const auto& name : m_UnitNames)
                m_UnitLabels.push_back(name.c_str());
        }
        static constexpr char s_TravelHelp[] = "Reload the mission at the selected area's player start. Unsaved progress will be lost.";
        rows.push_back({ "Mission area", area.Count ? m_UnitLabels[m_ChosenUnit] : "Unavailable", s_TravelHelp, Choice, ready && area.Count > 0, 0, m_UnitLabels.data(), m_UnitLabels.size(), m_ChosenUnit });
        rows.push_back({ "Load and travel to area", nullptr, s_TravelHelp, Action, ready && area.Count > 0 });
        const unsigned unit = static_cast<unsigned>(m_ChosenUnit + 1);
        rows.push_back({ "Load area", nullptr, "Stream into the inactive bank without moving the player. Areas sharing the current bank require travel.", Action, ready && area.allows(AreaAction::Load, unit) });
        rows.push_back({ "Unload area", nullptr, "Release the selected inactive area. Mission triggers can stream it back in.", Action, ready && area.allows(AreaAction::Unload, unit) });
        rows.push_back({ "Teleport to area start", nullptr, "Move to a loaded area's player start without restarting the mission.", Action, ready && area.allows(AreaAction::Teleport, unit) });
    }

    bool AreaPanel::apply(const blackout::PanelResult& result, std::size_t row)
    {
        if (!row && result.Event == blackout::PanelEvent::Select && result.Choice < m_UnitLabels.size())
            m_ChosenUnit = result.Choice;
        static constexpr std::array s_Actions{ AreaAction::Travel, AreaAction::Load, AreaAction::Unload, AreaAction::Teleport };
        if (!row || row > s_Actions.size() || result.Event != blackout::PanelEvent::Activate)
            return false;
        const auto action = s_Actions[row - 1];
        return MissionAreas::request(action, m_Area, static_cast<unsigned>(m_ChosenUnit + 1)) && (action == AreaAction::Travel || action == AreaAction::Teleport);
    }

    bool AreaPanel::status(char* buffer, std::size_t size) const
    {
        if (!m_Area.World)
            return false;
        std::snprintf(buffer, size, "Unit %u/%u   XYZ  %.1f   %.1f   %.1f", unsigned(m_Area.Current), unsigned(m_Area.Count), m_Position[0], m_Position[1], m_Position[2]);
        return true;
    }
}
