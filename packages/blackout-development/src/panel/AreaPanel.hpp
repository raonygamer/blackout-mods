#pragma once
#include "mission/MissionAreas.hpp"
#include <blackout/HUDPanels.hpp>
#include <string>
#include <vector>

namespace development
{
    class AreaPanel
    {
    public:
        void append(std::vector<blackout::PanelRow>& rows, bool ready);
        bool apply(const blackout::PanelResult& result, std::size_t row);
        bool status(char* buffer, std::size_t size) const;

    private:
        std::array<float, 3> m_Position{};
        AreaView m_Area;
        std::size_t m_ChosenUnit{};
        std::vector<std::string> m_UnitNames;
        std::vector<const char*> m_UnitLabels;
    };
}
