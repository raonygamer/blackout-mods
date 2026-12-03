#pragma once
#include "FloorCollision.hpp"
#include "FloorDrawing.hpp"
#include <atomic>
#include <blackout/ModAPI.hpp>
#include <blackout/ServiceRef.hpp>

namespace development
{
    // Experimental: hides the level, stops colliding with it and puts one flat chessboard floor at the player's
    // feet. Props, characters and the sky remain, and the AI still finds its way by the original map.
    class FlatArena
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static void update(bool gameplay);
        static void clear(); // the level is being left
        static bool available();
        static bool enabled();
        static void setEnabled(bool enabled); // any thread; applied by the game thread

    private:
        static FlatArena s_Instance;
        const blackout::ModAPI* m_API{};
        blackout::ServiceRef<blackout::GuestGraphicsMemory> m_Memory;
        blackout::GuestFunction m_Draw{}, m_Bucket{}, m_Objects{}, m_Details{}, m_Glows{};
        std::atomic<bool> m_Wanted{}, m_Active{};
        bool m_Available{}, m_Object{}, m_Drawn{}, m_Reported{};
        std::uint32_t m_World{};
        FloorCollision m_Collision;
        FloorDrawing m_Drawing;
        bool enter();
        void leave();
        static void draw(X86Context* cpu, std::uint8_t* base);
        static void bucket(X86Context* cpu, std::uint8_t* base);
        static void objects(X86Context* cpu, std::uint8_t* base);
        static void details(X86Context* cpu, std::uint8_t* base);
        static void glows(X86Context* cpu, std::uint8_t* base);
    };
}
