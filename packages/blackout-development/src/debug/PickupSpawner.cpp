#include "PickupSpawner.hpp"
#include "FreeCamera.hpp"
#include <bit>
#include <blackout/Context.hpp>
#include <blackout/GAllocator.hpp>

namespace development
{
    blackout::GuestFunction PickupSpawner::s_Allocate{};
    thread_local std::uint32_t* PickupSpawner::s_Result{};

    bool PickupSpawner::initialize(const blackout::ModAPI& api)
    {
        return api.registerHook(s_AllocatePickup, allocate, &s_Allocate) != 0;
    }

    void PickupSpawner::allocate(X86Context* cpu, std::uint8_t* base)
    {
        s_Allocate(cpu, base);
        if (s_Result)
            *s_Result = cpu->eax;
    }

    int PickupSpawner::spawn(std::uint32_t kind, std::uint32_t variant)
    {
        const auto manager = *s_Manager;
        const blackout::GPointer<GameCamera> camera(FreeCamera::current());
        if (kind >= 5 || variant > 255 || !manager || !camera || !camera->Render || !camera->Render->Frame)
            return -1;
        // The retail initializer copies four aligned rows during this call.
        constexpr unsigned alignment = 16;
        auto storage = blackout::GAllocator::allocate(sizeof(CameraMatrix) + alignment - 1);
        if (!storage)
            return -2;

        struct Allocation
        {
            blackout::GPointer<void> Base;

            ~Allocation()
            {
                blackout::GAllocator::free(Base);
            }
        } allocation{ storage };

        const blackout::GPointer<CameraMatrix> transform((storage.address() + alignment - 1) & ~(alignment - 1));
        const auto& cameraMatrix = camera->Render->Frame->Local;
        *transform = {};
        transform->Right.Direction[0] = transform->Up.Direction[1] = transform->Forward.Direction[2] = 1.f;
        transform->Position.Flags = std::bit_cast<std::uint32_t>(1.f);
        for (std::size_t i = 0; i < 3; ++i)
            transform->Position.Direction[i] = cameraMatrix.Position.Direction[i] + 3.f * cameraMatrix.Forward.Direction[i];
        std::uint32_t created{};

        struct Capture
        {
            std::uint32_t*& Slot;
            std::uint32_t* Previous;

            ~Capture()
            {
                Slot = Previous;
            }
        } capture{ s_Result, s_Result };

        s_Result = &created;
        s_Spawn.withRegisters({ { blackout::GuestRegister::EAX, manager } }, kind, variant, transform);
        return created ? 1 : -2;
    }
}
