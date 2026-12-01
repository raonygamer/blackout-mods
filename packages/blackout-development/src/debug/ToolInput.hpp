#pragma once
#include <blackout/ModAPI.hpp>

namespace development
{
    class ToolInput
    {
    public:
        static bool publish(const blackout::ModAPI& api);

    private:
        static bool key(int key, bool repeated);
        static bool motion(int x, int y);
        static bool blocksGame();
    };
}
