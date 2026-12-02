#pragma once
#include <blackout/HUDLayer.hpp>
#include <blackout/ModAPI.hpp>
#include <blackout/SubtitleProvider.hpp>

namespace subtitles
{
    class CaptionRenderer
    {
    public:
        static bool publish(const blackout::ModAPI& api);

    private:
        static CaptionRenderer s_Instance;
        bool prepare();
        void draw(const blackout::HUDCanvas& canvas) const;
        std::array<Caption, 2> m_Captions{};
    };
}
