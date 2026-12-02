#include "ActionList.hpp"
#include <algorithm>
#include <blackout/ServiceRef.hpp>
#include <blackout/ToolAction.hpp>

namespace development
{
    void ActionList::discover(const blackout::ModAPI& api, const blackout::ServiceDirectory& directory)
    {
        const auto revision = directory.revision();
        if (m_Revision == revision)
            return;
        std::vector<std::string> names;
        directory.visit(blackout::ToolActionPrefix, &names, [](void* context, const char* name)
        {
            static_cast<std::vector<std::string>*>(context)->emplace_back(name);
        });
        std::vector<Tool> tools;
        for (const auto& name : names)
        {
            blackout::ServiceRef<blackout::ToolAction> a(api, name.c_str());
            if (!a || !a->Label || !a->Button || !a->Count || !a->Choices || !a->Available || !a->Request)
                continue;
            auto& t = tools.emplace_back();
            t.Service = name;
            t.Label = a->Label;
            t.Button = a->Button;
            t.Description = a->Description ? a->Description : "";
            for (std::size_t i = 0; i < a->Count; ++i) t.Choices.emplace_back(a->Choices[i] ? a->Choices[i] : "");
            for (const auto& choice : t.Choices) t.Labels.push_back(choice.c_str());
            auto old = std::ranges::find(m_Tools, name, &Tool::Service);
            t.Selection = std::min<std::size_t>(old != m_Tools.end() ? old->Selection : a->DefaultChoice, a->Count - 1);
        }
        m_Tools = std::move(tools);
        m_Revision = revision;
    }

    void ActionList::append(const blackout::ModAPI& api, const blackout::ServiceDirectory& directory, std::vector<blackout::PanelRow>& rows, bool ready)
    {
        discover(api, directory);
        for (const auto& t : m_Tools)
        {
            rows.push_back({ t.Label.c_str(), t.Labels[t.Selection], t.Description.c_str(), blackout::PanelControl::Choice, true, 0, t.Labels.data(), t.Labels.size(), t.Selection });
            blackout::ServiceRef<blackout::ToolAction> action(api, t.Service.c_str());
            rows.push_back({ t.Button.c_str(), nullptr, t.Description.c_str(), blackout::PanelControl::Action, ready && action && action->Available() });
        }
    }

    bool ActionList::apply(const blackout::ModAPI& api, std::size_t row, const blackout::PanelResult& result)
    {
        auto& t = m_Tools[row / 2];
        if (!(row % 2) && result.Event == blackout::PanelEvent::Select && result.Choice < t.Labels.size())
            t.Selection = result.Choice;
        if (row % 2 && result.Event == blackout::PanelEvent::Activate)
        {
            blackout::ServiceRef<blackout::ToolAction> action(api, t.Service.c_str());
            return action && action->Available() && action->Request(static_cast<std::uint32_t>(t.Selection));
        }
        return false;
    }
}
