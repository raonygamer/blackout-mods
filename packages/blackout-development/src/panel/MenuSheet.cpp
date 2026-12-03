#include "MenuSheet.hpp"
#include <algorithm>
#include <utility>

namespace development
{
    using blackout::PanelControl;
    using blackout::PanelEvent;
    using blackout::PanelResult;

    void MenuSheet::clear()
    {
        m_Rows.clear();
        m_Handlers.clear();
        m_Text.clear();
        m_Lists.clear();
    }

    const char* MenuSheet::keep(std::string text)
    {
        return m_Text.emplace_back(std::move(text)).c_str();
    }

    std::vector<blackout::PanelRow>& MenuSheet::rows()
    {
        return m_Rows;
    }

    void MenuSheet::add(const blackout::PanelRow& row, Handler handler)
    {
        m_Handlers.resize(m_Rows.size());
        m_Rows.push_back(row);
        m_Handlers.push_back(std::move(handler));
    }

    void MenuSheet::header(const char* title)
    {
        add({ title, nullptr, "", PanelControl::Header, false }, {});
    }

    void MenuSheet::info(const char* label, std::string value, const char* help)
    {
        add({ label, keep(std::move(value)), help, PanelControl::Action, false }, {});
    }

    void MenuSheet::button(const char* label, const char* help, bool enabled, std::function<bool()> press)
    {
        add({ label, nullptr, help, PanelControl::Action, enabled }, [press = std::move(press)](const PanelResult& result)
        {
            return result.Event == PanelEvent::Activate && press();
        });
    }

    void MenuSheet::toggle(const char* label, const char* help, bool value, bool enabled, std::function<void(bool)> change)
    {
        add({ label, value ? "ON" : "OFF", help, PanelControl::Action, enabled }, [value, change = std::move(change)](const PanelResult& result)
        {
            if (result.Event == PanelEvent::Activate)
                change(!value);
            return false;
        });
    }

    void MenuSheet::choice(const char* label, const char* help, std::vector<std::string> choices, std::size_t selected, bool enabled, std::function<void(std::size_t)> change)
    {
        if (choices.empty())
        {
            add({ label, "none", help, PanelControl::Action, false }, {});
            return;
        }
        auto& list = m_Lists.emplace_back();
        for (auto& text : choices) list.push_back(keep(std::move(text)));
        selected = std::min(selected, list.size() - 1);
        add({ label, list[selected], help, PanelControl::Choice, enabled, 0, list.data(), list.size(), selected }, [change = std::move(change)](const PanelResult& result)
        {
            if (result.Event == PanelEvent::Select)
                change(result.Choice);
            return false;
        });
    }

    void MenuSheet::slider(const char* label, std::string value, const char* help, float fraction, bool enabled, std::function<void(float)> change)
    {
        add({ label, keep(std::move(value)), help, PanelControl::Slider, enabled, fraction }, [change = std::move(change)](const PanelResult& result)
        {
            if (result.Event == PanelEvent::SetFraction)
                change(result.Fraction);
            return false;
        });
    }

    void MenuSheet::handle(std::size_t first, std::function<bool(std::size_t, const PanelResult&)> handler)
    {
        m_Handlers.resize(first);
        for (std::size_t row = first; row < m_Rows.size(); ++row)
            m_Handlers.push_back([handler, relative = row - first](const PanelResult& result)
            {
                return handler(relative, result);
            });
    }

    bool MenuSheet::apply(const PanelResult& result) const
    {
        return result.Row < m_Handlers.size() && m_Handlers[result.Row] && m_Handlers[result.Row](result);
    }
}
