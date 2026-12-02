#pragma once
#include <algorithm>
#include <blackout/GFunction.hpp>
#include <blackout/RetailFilmPlayer.hpp>
#include <blackout/RetailGameState.hpp>

namespace development
{
    // US retail frontend registers StartNewMission in the callback table at 0x20F461.
    struct FrontendCallback
    {
        std::uint32_t Name;
        blackout::GFunction<void(std::uint32_t)> Handler;
    };

    struct MissionFrontend
    {
        static const blackout::GPointer<blackout::GPointer<MissionFrontend>> Current;
        blackout::Padding<4> BeforeCallbacks;
        FrontendCallback Callbacks[0x6E];
        blackout::Padding<0x381C - 4 - sizeof(Callbacks)> BeforePage;
        std::uint32_t PageState;
        blackout::Padding<0x3884 - 0x3820> BeforeRequested;
        std::uint32_t Requested;
        blackout::Padding<4> BeforeLeaving;
        std::uint32_t Leaving;
        blackout::Padding<0x390F - 0x3890> BeforeReady;
        std::uint8_t Ready;
        static constexpr blackout::GFunction<void(std::uint32_t)> RestartMission{ 0x124190 };
        static constexpr blackout::GFunction<void(std::uint32_t)> StartNewMission{ 0x20DEF0 };
        static constexpr blackout::GFunction<void(std::uint32_t)> StartSelectedMission{ 0x20DE00 };

        bool canStart() const
        {
            return Ready && PageState == 2 && !Requested && !Leaving &&
                   std::ranges::find(Callbacks, StartNewMission, &FrontendCallback::Handler) != std::end(Callbacks);
        }
    };

    struct Controller
    {
        blackout::Padding<0x0C> BeforeConnection;
        std::uint32_t Connected;
        blackout::Padding<0xA8 - 0x10> BeforeButtons;
        std::uint16_t Pressed;
    };

    struct ControllerManager
    {
        static const blackout::GPointer<blackout::GPointer<ControllerManager>> Current;
        static constexpr blackout::GPointer<std::uint32_t> InputMap{ 0x2F3BD4 };
        static constexpr blackout::GFunction<void()> BindStart{ 0x11A750 };
        blackout::Padding<0x518> BeforeFirst;
        Controller First;
    };

    inline constexpr blackout::GPointer<blackout::GPointer<MissionFrontend>> MissionFrontend::Current{ 0x2D199C };
    inline constexpr blackout::GPointer<blackout::GPointer<ControllerManager>> ControllerManager::Current{ 0x2D45E8 };
    static_assert(offsetof(MissionFrontend, Callbacks) + offsetof(FrontendCallback, Handler) == 8 && sizeof(FrontendCallback) == 8);
    static_assert(offsetof(MissionFrontend, PageState) == 0x381C && offsetof(MissionFrontend, Ready) == 0x390F);
    static_assert(offsetof(ControllerManager, First) == 0x518 && offsetof(Controller, Pressed) == 0xA8);
}
