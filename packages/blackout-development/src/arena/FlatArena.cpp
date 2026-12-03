#include "FlatArena.hpp"
#include "game/ActorLayout.hpp"
#include <blackout/Context.hpp>

namespace development
{
    FlatArena FlatArena::s_Instance;

    namespace
    {
        constexpr float s_Reach = 200.f; // metres from the centre to each edge

        std::uint32_t& argument(X86Context* cpu, unsigned index)
        {
            return *blackout::GPointer<std::uint32_t>(cpu->esp + 4 + index * 4);
        }
    }

    bool FlatArena::initialize(const blackout::ModAPI& api)
    {
        auto& self = s_Instance;
        if (!api.ImageSHA1 || s_ActorImage != api.ImageSHA1)
            return true;
        self.m_API = &api;
        self.m_Memory = { api, blackout::GuestGraphicsMemoryService };
        self.m_Available = self.m_Memory && blackout::bindGuestMemory(api) &&
                           api.registerHook(DrawBatch::Draw, draw, &self.m_Draw) &&
                           api.registerHook(DrawBatch::Bucket, bucket, &self.m_Bucket) &&
                           api.registerHook(DrawBatch::Objects, objects, &self.m_Objects) &&
                           api.registerHook(DrawBatch::Details, details, &self.m_Details) &&
                           api.registerHook(DrawBatch::Glows, glows, &self.m_Glows);
        return self.m_Available;
    }

    bool FlatArena::available()
    {
        return s_Instance.m_Available;
    }

    bool FlatArena::enabled()
    {
        return s_Instance.m_Wanted;
    }

    void FlatArena::setEnabled(bool enabled)
    {
        s_Instance.m_Wanted = enabled && s_Instance.m_Available;
    }

    bool FlatArena::enter()
    {
        const auto world = *retail::World::Current;
        const auto player = playerActor();
        if (!world || !player)
            return false;
        const std::array<float, 3> feet{ player->Position[0], player->Position[1], player->Position[2] };
        if (!m_Collision.prepare(feet, s_Reach) || !m_Drawing.prepare(*m_Memory, feet, s_Reach))
            return false;
        m_World = world.address();
        m_Reported = false;
        m_API->log("flat arena: floor placed at the player's feet");
        return true;
    }

    void FlatArena::leave()
    {
        if (!m_Active.exchange(false))
            return;
        m_Collision.restore(m_World);
        m_Drawing.release(*m_Memory);
        m_API->log("flat arena: level restored");
    }

    void FlatArena::update(bool gameplay)
    {
        auto& self = s_Instance;
        if (!self.m_Available || !gameplay)
            return;
        if (!self.m_Wanted)
        {
            self.leave();
            return;
        }
        if (!self.m_Active)
        {
            if (!self.enter())
            {
                self.m_Wanted = false;
                self.m_API->log("flat arena: could not be set up");
                return;
            }
            self.m_Active = true;
        }
        self.m_Collision.apply(self.m_World);
    }

    void FlatArena::clear()
    {
        auto& self = s_Instance;
        self.m_Wanted = false;
        if (self.m_Available)
            self.leave();
    }

    void FlatArena::draw(X86Context* cpu, std::uint8_t* base)
    {
        auto& self = s_Instance;
        const blackout::GPointer<DrawBatch> batch(self.m_Active && !self.m_Object ? argument(cpu, 0) : 0u);
        if (!batch || !batch->level())
        {
            self.m_Draw(cpu, base);
            return;
        }
        // one floor for each queue, in place of its first level batch that can carry it
        if (!self.m_Drawn)
            if (const auto floor = self.m_Drawing.substitute(*self.m_Memory, argument(cpu, 0), argument(cpu, 2)))
            {
                if (!self.m_Reported)
                {
                    self.m_Reported = true;
                    self.m_API->log("flat arena: floor drawn");
                }
                self.m_Drawn = true;
                argument(cpu, 0) = floor;
                self.m_Draw(cpu, base);
                return;
            }
        // skipped: the callee removes its return address and five arguments
        cpu->esp += 6 * 4;
    }

    void FlatArena::bucket(X86Context* cpu, std::uint8_t* base)
    {
        s_Instance.m_Drawn = false;
        s_Instance.m_Bucket(cpu, base);
    }

    void FlatArena::objects(X86Context* cpu, std::uint8_t* base)
    {
        struct Scope
        {
            bool& Flag;
            bool Previous;

            ~Scope()
            {
                Flag = Previous;
            }
        } const scope{ s_Instance.m_Object, s_Instance.m_Object };

        s_Instance.m_Object = true;
        s_Instance.m_Objects(cpu, base);
    }

    void FlatArena::details(X86Context* cpu, std::uint8_t* base)
    {
        if (!s_Instance.m_Active)
        {
            s_Instance.m_Details(cpu, base);
            return;
        }
        cpu->esp += 4;
    }

    void FlatArena::glows(X86Context* cpu, std::uint8_t* base)
    {
        if (!s_Instance.m_Active)
        {
            s_Instance.m_Glows(cpu, base);
            return;
        }
        cpu->esp += 2 * 4;
    }
}
