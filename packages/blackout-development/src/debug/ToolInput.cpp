#include "ToolInput.hpp"
#include "FreeCamera.hpp"
#include "enemies/EnemyDirector.hpp"
#include "panel/DevMenu.hpp"
#include <blackout/InputCapture.hpp>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace development
{
    bool ToolInput::key(int key, bool repeated)
    {
        if (key == VK_ESCAPE && FreeCamera::panelOpen())
        {
            FreeCamera::setPanel(false);
            return true;
        }
        if ((key == 'G' || key == 'X') && FreeCamera::flying() && !FreeCamera::panelOpen())
        {
            if (!repeated)
            {
                if (key == 'G')
                    DevMenu::requestSpawn();
                else
                    EnemyDirector::freeze(!EnemyDirector::frozen());
            }
            return true;
        }
        if (key != VK_F6 && key != VK_F7 && key != VK_F10)
            return false;
        if (!repeated)
        {
            if (key == VK_F6)
                FreeCamera::setFlying(!FreeCamera::flying());
            else
                FreeCamera::setPanel(!FreeCamera::panelOpen());
        }
        return true;
    }

    bool ToolInput::motion(int x, int y)
    {
        if (!FreeCamera::flying() || FreeCamera::panelOpen())
            return false;
        FreeCamera::motion(x, y);
        return true;
    }

    bool ToolInput::blocksGame()
    {
        return FreeCamera::flying() || FreeCamera::panelOpen();
    }

    bool ToolInput::publish(const blackout::ModAPI& api)
    {
        static constexpr blackout::InputCapture s_Capture{ key, motion, blocksGame, FreeCamera::panelOpen };
        return api.publishService("input.capture.blackout-development", &s_Capture);
    }
}
