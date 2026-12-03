#pragma once
#include "Generator.hpp"
#include "Options.hpp"
#include <blackout/ModAPI.hpp>

namespace upscaler
{
    // The mod's tab under Options > MOD SETTINGS: what to generate, how far it is, and the buttons.
    class Page
    {
    public:
        // before publish(), the options the saved settings describe
        static bool publish(const blackout::ModAPI& api, Cache& cache);
        static Options options();
        static void attach(Generator* generator);
    };
}
