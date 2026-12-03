#pragma once
#include "MenuSheet.hpp"
#include "enemies/EnemyDirector.hpp"

namespace development
{
    // The menu's view of the AI: the characters in play and the spawner.
    class EnemyPages
    {
    public:
        void enemies(MenuSheet& sheet, const EnemySnapshot& view, bool ready);
        void spawner(MenuSheet& sheet, const EnemySnapshot& view, bool ready);
        void spawnChosen() const; // the keyboard shortcut of the free camera

    private:
        unsigned m_Chosen{};
        std::uint32_t m_Type{};
        unsigned m_Count{ 1 };
        float m_Distance{ 8.f };
        bool m_CameraHeight{};
    };
}
