#pragma once
#include "CameraLayout.hpp"
#include <atomic>
#include <blackout/KeyboardBindings.hpp>
#include <chrono>

namespace development
{
    class FreeCamera
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static void update(bool gameplay, bool focused);
        static void reset();
        static bool flying();
        static void setFlying(bool enabled);
        static bool panelOpen();
        static void setPanel(bool open);
        static void motion(int x, int y);
        static float speed();
        static void setSpeed(float speed);
        static std::uint32_t current();

    private:
        using Clock = std::chrono::steady_clock;
        static FreeCamera s_Instance;
        const blackout::ModAPI* m_API{};
        const blackout::KeyboardHardware* m_Keys{};
        blackout::GuestFunction m_Update{}, m_Draw{};
        std::atomic<bool> m_Flying{}, m_Panel{}, m_Focused{};
        std::atomic<int> m_MouseX{}, m_MouseY{};
        std::atomic<float> m_Speed{ 8.f };
        std::atomic<std::uint32_t> m_Camera{};
        std::atomic<unsigned> m_Activation{};
        unsigned m_LastActivation{};
        std::uint32_t m_LastWorld{};
        Clock::time_point m_LastTick{};
        Vector m_Position{};
        float m_Yaw{}, m_Pitch{}, m_Hand{}, m_UpSign{};
        void transform(CameraFrame& frame);
        std::uint32_t findCamera() const;
        static void tick(X86Context* cpu, std::uint8_t* base);
        static void draw(X86Context* cpu, std::uint8_t* base);
    };
}
