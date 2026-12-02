#pragma once
#include <blackout/HUDPanels.hpp>
#include <blackout/ModAPI.hpp>
#include <blackout/ServiceDirectory.hpp>
#include <limits>
#include <string>
#include <vector>

namespace development
{
    class ActionList
    {
    public:
        void append(const blackout::ModAPI&, const blackout::ServiceDirectory&, std::vector<blackout::PanelRow>&, bool ready);
        bool apply(const blackout::ModAPI&, std::size_t relativeRow, const blackout::PanelResult&);

        std::size_t size() const
        {
            return m_Tools.size() * 2;
        }

    private:
        struct Tool
        {
            std::string Service, Label, Button, Description;
            std::vector<std::string> Choices;
            std::vector<const char*> Labels;
            std::size_t Selection{};
        };

        std::vector<Tool> m_Tools;
        std::uint64_t m_Revision{ std::numeric_limits<std::uint64_t>::max() };
        void discover(const blackout::ModAPI&, const blackout::ServiceDirectory&);
    };
}
