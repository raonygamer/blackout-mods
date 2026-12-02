#pragma once
#include <blackout/ModAPI.hpp>

namespace development
{
    class ThreadReport
    {
    public:
        static void write(const blackout::ModAPI& api);
    };
}
