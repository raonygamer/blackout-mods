#pragma once
#include <array>
#include <blackout/GPointer.hpp>
#include <blackout/Padding.hpp>

namespace development
{
    using Vector = std::array<float, 3>;

    struct MatrixAxis
    {
        Vector Direction;
        std::uint32_t Flags;
    };

    struct CameraMatrix
    {
        MatrixAxis Right, Up, Forward, Position;
    };

    struct CameraFrame
    {
        blackout::Padding<0x10> Header;
        CameraMatrix Local, World;
    };

    struct RenderCamera
    {
        blackout::Padding<4> Header;
        blackout::GPointer<CameraFrame> Frame;
    };

    struct GameCamera
    {
        static constexpr std::uint32_t Update = 0xD2F40;
        blackout::Padding<0x58> Header;
        blackout::GPointer<RenderCamera> Render;
        blackout::Padding<0xC> BeforeTarget;
        blackout::GPointer<void> Target;
    };

    struct CameraOwner
    {
        static const blackout::GPointer<blackout::GPointer<CameraOwner>> Current;
        blackout::Padding<0x740> BeforeTarget;
        blackout::Padding<0x16A4 - 0x740> Target;
        std::uint8_t Active;
    };

    struct DrawList
    {
        static constexpr std::uint32_t Draw = 0x176F60;
        blackout::Padding<0x18> Fields;
    };

    struct CameraDisplay
    {
        static const blackout::GPointer<blackout::GPointer<CameraDisplay>> Current;
        blackout::Padding<0xCA6C> BeforeLists;
        DrawList SceneLists[5], Viewmodel;
        blackout::Padding<0xD450 - 0xCA6C - 6 * sizeof(DrawList)> BeforeCamera;
        GameCamera Camera;
    };

    // US retail display list construction and world-camera update.
    inline constexpr blackout::GPointer<blackout::GPointer<CameraDisplay>> CameraDisplay::Current{ 0x2D67F4 };
    inline constexpr blackout::GPointer<blackout::GPointer<CameraOwner>> CameraOwner::Current{ 0x2D12B8 };
    static_assert(sizeof(CameraMatrix) == 0x40 && offsetof(CameraFrame, World) == 0x50);
    static_assert(offsetof(GameCamera, Target) == 0x68 && offsetof(CameraOwner, Active) == 0x16A4);
    static_assert(offsetof(CameraDisplay, Camera) == 0xD450 && offsetof(CameraDisplay, Viewmodel) == 0xCAE4);
}
