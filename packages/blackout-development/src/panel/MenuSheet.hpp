#pragma once
#include <blackout/HUDPanels.hpp>
#include <deque>
#include <functional>
#include <string>
#include <vector>

namespace development
{
    // The rows of one frame of one tab, each with what it does. Handlers return true to close the menu and the
    // free camera, for actions that need the player back.
    class MenuSheet
    {
    public:
        using Handler = std::function<bool(const blackout::PanelResult&)>;

        void clear();
        void header(const char* title);
        void info(const char* label, std::string value, const char* help = "");
        void button(const char* label, const char* help, bool enabled, std::function<bool()> press);
        void toggle(const char* label, const char* help, bool value, bool enabled, std::function<void(bool)> change);
        void choice(const char* label, const char* help, std::vector<std::string> choices, std::size_t selected, bool enabled, std::function<void(std::size_t)> change);
        void slider(const char* label, std::string value, const char* help, float fraction, bool enabled, std::function<void(float)> change);
        // rows built by someone else, handled by their position among themselves
        std::vector<blackout::PanelRow>& rows();
        void handle(std::size_t first, std::function<bool(std::size_t, const blackout::PanelResult&)> handler);
        bool apply(const blackout::PanelResult& result) const;

    private:
        std::vector<blackout::PanelRow> m_Rows;
        std::vector<Handler> m_Handlers;
        std::deque<std::string> m_Text;
        std::deque<std::vector<const char*>> m_Lists;
        const char* keep(std::string text);
        void add(const blackout::PanelRow& row, Handler handler);
    };
}
