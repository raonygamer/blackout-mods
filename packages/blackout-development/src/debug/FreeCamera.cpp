#include "FreeCamera.hpp"
#include <algorithm>
#include <blackout/Context.hpp>
#include <blackout/DevelopmentTools.hpp>
#include <blackout/RetailGameState.hpp>
#include <blackout/ServiceRef.hpp>
#include <cmath>
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace development
{
    FreeCamera FreeCamera::s_Instance;

    bool FreeCamera::initialize(const blackout::ModAPI& api)
    {
        auto& self = s_Instance;
        blackout::ServiceRef<blackout::KeyboardHardware> keys(api, blackout::KeyboardHardwareService);
        if (!keys || !blackout::bindGuestMemory(api))
            return false;
        self.m_Keys = &*keys;
        self.m_API = &api;
        reset();
        static constexpr blackout::DebugControls s_Controls{ flying, setFlying, setPanel, panelOpen, speed, setSpeed, current };
        return api.publishService(blackout::DebugControlsService, &s_Controls) && api.registerHook(GameCamera::Update, tick, &self.m_Update) && api.registerHook(DrawList::Draw, draw, &self.m_Draw);
    }

    std::uint32_t FreeCamera::findCamera() const
    {
        const auto display = *CameraDisplay::Current;
        const auto owner = *CameraOwner::Current;
        if (!display || !owner)
            return 0;
        std::uint8_t active{};
        std::uint32_t target{};
        const auto address = display.address() + offsetof(CameraDisplay, Camera);
        if (!m_API->readGuest(owner.address() + offsetof(CameraOwner, Active), &active, sizeof(active)) || !active ||
            !m_API->readGuest(address + offsetof(GameCamera, Target), &target, sizeof(target)) || target != owner.address() + offsetof(CameraOwner, Target))
            return 0;
        return address;
    }

    void FreeCamera::update(bool gameplay, bool focused)
    {
        auto& self = s_Instance;
        self.m_Focused = focused;
        self.m_Camera = gameplay ? self.findCamera() : 0;
        if (!self.m_Camera)
            setFlying(false);
    }

    void FreeCamera::reset()
    {
        setFlying(false);
        setPanel(false);
        s_Instance.m_Camera = 0;
    }

    void FreeCamera::setFlying(bool enabled)
    {
        auto& self = s_Instance;
        enabled = enabled && current();
        if (self.m_Flying.exchange(enabled) != enabled)
        {
            ++self.m_Activation;
            self.m_MouseX = self.m_MouseY = 0;
        }
    }

    bool FreeCamera::flying()
    {
        return s_Instance.m_Flying;
    }

    bool FreeCamera::panelOpen()
    {
        return s_Instance.m_Panel;
    }

    void FreeCamera::setPanel(bool open)
    {
        s_Instance.m_Panel = open;
        s_Instance.m_MouseX = s_Instance.m_MouseY = 0;
    }

    void FreeCamera::motion(int x, int y)
    {
        s_Instance.m_MouseX += x;
        s_Instance.m_MouseY += y;
    }

    float FreeCamera::speed()
    {
        return s_Instance.m_Speed;
    }

    void FreeCamera::setSpeed(float speed)
    {
        if (std::isfinite(speed))
            s_Instance.m_Speed = std::clamp(speed, .5f, 80.f);
    }

    std::uint32_t FreeCamera::current()
    {
        return s_Instance.m_Camera;
    }

    void FreeCamera::tick(X86Context* cpu, std::uint8_t* base)
    {
        const auto camera = blackout::GPointer<GameCamera>(cpu->edi);
        auto& self = s_Instance;
        self.m_Update(cpu, base);
        if (!flying() || camera.address() != current() || !camera->Render || !camera->Render->Frame)
            return;
        self.transform(*camera->Render->Frame);
    }

    void FreeCamera::draw(X86Context* cpu, std::uint8_t* base)
    {
        if (flying())
        {
            const auto display = *CameraDisplay::Current;
            if (display && cpu->esi == display.address() + offsetof(CameraDisplay, Viewmodel))
            {
                cpu->esp += sizeof(std::uint32_t);
                return;
            }
        }
        s_Instance.m_Draw(cpu, base);
    }

    void FreeCamera::transform(CameraFrame& frame)
    {
        auto& local = frame.Local;
        const auto now = Clock::now();
        const auto world = (*retail::World::Current).address();
        const auto activation = m_Activation.load();
        if (m_LastActivation != activation || world != m_LastWorld)
        {
            m_LastTick = now;
            m_LastActivation = activation;
            m_LastWorld = world;
            m_Position = local.Position.Direction;
            const auto& forward = local.Forward.Direction;
            const auto& right = local.Right.Direction;
            m_Yaw = std::atan2(forward[0], forward[2]);
            m_Pitch = std::asin(std::clamp(forward[1], -1.f, 1.f));
            m_Hand = std::cos(m_Yaw) * right[0] - std::sin(m_Yaw) * right[2] < 0 ? -1.f : 1.f;
            m_UpSign = m_Hand * local.Up.Direction[1] < 0 ? -1.f : 1.f;
            m_API->log("Free camera attached to world camera");
        }
        const float dt = std::clamp(std::chrono::duration<float>(now - m_LastTick).count(), 0.f, .05f);
        m_LastTick = now;
        const auto dx = m_MouseX.exchange(0), dy = m_MouseY.exchange(0);
        const bool controls = m_Focused && !m_Panel;
        if (controls)
        {
            m_Yaw -= m_Hand * float(dx) * .0015f;
            m_Pitch = std::clamp(m_Pitch - float(dy) * .0015f, -1.5533f, 1.5533f);
        }
        const float sy = std::sin(m_Yaw), cy = std::cos(m_Yaw), sp = std::sin(m_Pitch), cp = std::cos(m_Pitch);
        local.Right.Direction = { m_Hand * cy, 0, -m_Hand * sy };
        local.Up.Direction = { -m_Hand * m_UpSign * sp * sy, m_Hand * m_UpSign * cp, -m_Hand * m_UpSign * sp * cy };
        local.Forward.Direction = { cp * sy, sp, cp * cy };
        if (controls)
        {
            const float forward = float(m_Keys->held('W')) - float(m_Keys->held('S'));
            const float side = float(m_Keys->held('D')) - float(m_Keys->held('A'));
            const float vertical = float(m_Keys->held(VK_SPACE)) - float(m_Keys->held(VK_CONTROL));
            const float distance = speed() * dt * (m_Keys->held(VK_SHIFT) ? 4.f : 1.f) / std::max(1.f, std::sqrt(forward * forward + side * side + vertical * vertical));
            for (std::size_t i = 0; i < m_Position.size(); ++i)
                m_Position[i] += distance * (forward * local.Forward.Direction[i] - side * local.Right.Direction[i]);
            m_Position[1] += distance * vertical;
        }
        local.Position.Direction = m_Position;
        frame.World.Right.Direction = local.Right.Direction;
        frame.World.Up.Direction = local.Up.Direction;
        frame.World.Forward.Direction = local.Forward.Direction;
        frame.World.Position.Direction = local.Position.Direction;
    }
}
