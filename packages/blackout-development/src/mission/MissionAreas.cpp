#include "MissionAreas.hpp"
#include "AreaWorld.hpp"
#include "MissionFrontend.hpp"
#include <algorithm>
#include <blackout/Context.hpp>
#include <cstdio>
#include <utility>

namespace development
{
    const blackout::ModAPI* MissionAreas::s_API;
    std::array<float, 3> MissionAreas::s_PlayerPosition{};
    std::mutex MissionAreas::s_Mutex;
    AreaView MissionAreas::s_View;
    std::optional<MissionAreas::Request> MissionAreas::s_Request;
    blackout::GuestFunction MissionAreas::s_Activate, MissionAreas::s_Advance;
    std::uint32_t MissionAreas::s_OverrideWorld;
    int MissionAreas::s_DeferredAdvance;
    std::uint64_t MissionAreas::s_Revision;
    unsigned MissionAreas::s_WarpedUnit;

    bool AreaView::allows(AreaAction action, unsigned unit) const
    {
        if (!World || !unit || unit > Count)
            return false;
        if (action == AreaAction::Travel)
            return true;
        const int target = static_cast<int>(unit);
        if (action == AreaAction::Teleport)
            return std::ranges::find(Resident, target) != Resident.end();
        if (action != AreaAction::Load && action != AreaAction::Unload)
            return false;
        return StreamAvailable && ((unit ^ Current) & 1) &&
               (action == AreaAction::Load ? Resident[1 - CurrentSlot] != target : Resident[1 - CurrentSlot] == target);
    }

    AreaView MissionAreas::inspect()
    {
        const auto game = *retail::Game::Current;
        const auto world = AreaWorld::current();
        const blackout::GPointer<GameplayTransition> flow(game.address());
        if (!flow || !world || flow->Next || flow->State.address() != game.address() + offsetof(GameplayTransition, GameplayState) ||
            world->State != AreaSlot::Ready || !world->Mission || world->Level != game->Level)
            return {};
        const auto& mission = *world->Mission;
        if (mission.Level != world->Level || world->Unit < 1 || world->Unit > mission.UnitCount)
            return {};
        const auto slot = world->slotFor(world->Unit);
        AreaView view{ world.address(), mission.Level, mission.UnitCount, static_cast<std::uint8_t>(world->Unit), static_cast<std::uint8_t>(slot) };
        for (unsigned i = 0; i < world->Slots.size(); ++i)
        {
            const auto& entry = world->Slots[i];
            if (entry.State == AreaSlot::Ready && entry.settled() && entry.Stage && entry.Stage->Spawn)
                view.Resident[i] = entry.Resident;
        }
        view.PlayerUnit = static_cast<std::uint8_t>(s_WarpedUnit ? s_WarpedUnit : view.Current);
        const auto& spare = world->Slots[1 - slot];
        view.StreamAvailable = view.Resident[slot] == world->Unit && !world->Transition && view.PlayerUnit == view.Current && !spare.Active && spare.settled();
        return view;
    }

    bool MissionAreas::initialize(const blackout::ModAPI& api)
    {
        s_API = &api;
        static constexpr blackout::DevelopmentAreas s_Service{ describe, submit };
        return api.publishService(blackout::DevelopmentAreasService, &s_Service) && api.registerHook(AreaWorld::ActivateNext, activate, &s_Activate) && api.registerHook(AreaWorld::AdvanceToNext, advance, &s_Advance);
    }

    AreaView MissionAreas::current(std::array<float, 3>& position)
    {
        std::lock_guard lock(s_Mutex);
        position = s_PlayerPosition;
        return s_View;
    }

    bool MissionAreas::request(AreaAction action, AreaView source, unsigned unit)
    {
        std::lock_guard lock(s_Mutex);
        if (source != s_View || !source.allows(action, unit) || s_Request)
            return false;
        s_Request = Request{ action, unit };
        return true;
    }

    blackout::MissionArea MissionAreas::describe(unsigned unit)
    {
        std::lock_guard lock(s_Mutex);
        const auto& v = s_View;
        if (!unit)
            unit = v.Current;
        return { s_Revision, v.Level, v.Count, v.Current, unit,
                 unit && unit <= v.Count && std::ranges::find(v.Resident, static_cast<int>(unit)) != v.Resident.end(),
                 !s_Request && v.allows(AreaAction::Load, unit), !s_Request && v.allows(AreaAction::Unload, unit),
                 !s_Request && v.allows(AreaAction::Teleport, unit), !s_Request && v.allows(AreaAction::Travel, unit) };
    }

    bool MissionAreas::submit(AreaAction action, unsigned unit, std::uint64_t revision)
    {
        std::lock_guard lock(s_Mutex);
        if (revision != s_Revision || s_Request || !s_View.allows(action, unit))
            return false;
        s_Request = Request{ action, unit };
        return true;
    }

    void MissionAreas::clear()
    {
        std::lock_guard lock(s_Mutex);
        ++s_Revision;
        s_View = {};
        s_WarpedUnit = 0;
        s_Request.reset();
        s_OverrideWorld = 0;
        s_DeferredAdvance = 0;
    }

    void MissionAreas::stream(const AreaView& view, int unit)
    {
        const auto world = AreaWorld::current();
        const auto index = 1 - view.CurrentSlot;
        const blackout::GPointer<AreaSlot> slot(world.address() + offsetof(AreaWorld, Slots) + index * sizeof(AreaSlot));
        // Release through the streaming allocator without generating a gameplay checkpoint.
        if (slot->Resident > 0)
            AreaSlot::Release(slot);
        slot->Requested = unit;
    }

    bool MissionAreas::restoreNext(std::uint32_t address)
    {
        if (!address || address != s_OverrideWorld)
            return true;
        const auto view = inspect();
        if (view.World != address)
            return false;
        const int next = view.Current + 1;
        if (next > view.Count || view.Resident[1 - view.CurrentSlot] == next)
        {
            s_OverrideWorld = 0;
            return true;
        }
        if (view.StreamAvailable)
            stream(view, next);
        return false;
    }

    void MissionAreas::activate(X86Context* cpu, std::uint8_t* base)
    {
        if (s_OverrideWorld && cpu->esi == s_OverrideWorld && cpu->ecx == unsigned(AreaWorld::current()->Unit) && !restoreNext(cpu->esi))
        {
            cpu->eax &= ~0xffu;
            cpu->esp += sizeof(std::uint32_t);
            return;
        }
        s_Activate(cpu, base);
    }

    void MissionAreas::advance(X86Context* cpu, std::uint8_t* base)
    {
        if (s_OverrideWorld && cpu->ecx == s_OverrideWorld)
        {
            const int next = blackout::GPointer<int>(cpu->esp)[1];
            if (next == AreaWorld::current()->Unit + 1 && !restoreNext(cpu->ecx))
            {
                s_DeferredAdvance = next;
                cpu->esp += 2 * sizeof(std::uint32_t);
                return;
            }
        }
        s_Advance(cpu, base);
    }

    void MissionAreas::update(bool gameplay)
    {
        if (const auto world = gameplay ? AreaWorld::current() : blackout::GPointer<AreaWorld>{}; gameplay && (!world || world->State != AreaSlot::Ready))
        {
            s_OverrideWorld = 0;
            s_DeferredAdvance = 0;
            s_WarpedUnit = 0;
        }
        else if (world && world->Unit == static_cast<int>(s_WarpedUnit))
            s_WarpedUnit = 0;
        const auto view = gameplay ? inspect() : AreaView{};
        std::optional<Request> request;
        {
            std::lock_guard lock(s_Mutex);
            if (s_View == view)
                request = s_Request;
            else
                ++s_Revision;
            s_Request.reset();
            s_View = view;
            if (view.World)
                s_PlayerPosition = AreaWorld::current()->Player.Position;
        }
        if (s_DeferredAdvance && view.World && restoreNext(view.World))
        {
            const int next = std::exchange(s_DeferredAdvance, 0);
            if (next == view.Current + 1)
                blackout::GFunction<void(int)>(AreaWorld::AdvanceToNext).withRegisters({ { blackout::GuestRegister::ECX, view.World } }, next);
            return;
        }
        if (!request || !view.allows(request->Action, request->Unit))
            return;
        const auto unit = request->Unit;
        const auto world = AreaWorld::current();
        switch (request->Action)
        {
        case AreaAction::Travel: {
            const auto game = *retail::Game::Current;
            s_WarpedUnit = 0;
            s_OverrideWorld = 0;
            s_DeferredAdvance = 0;
            game->Checkpoint = 1;
            MissionFrontend::RestartMission(0);
            game->Stage = static_cast<std::uint8_t>(unit);
            break;
        }
        case AreaAction::Teleport: {
            const auto spawn = world->Slots[world->slotFor(unit)].Stage->Spawn;
            char message[128];
            const auto& point = spawn->PositionAndHeading;
            std::snprintf(message, sizeof(message), "Teleporting to unit %u at %.2f, %.2f, %.2f", unit, point[0], point[1], point[2]);
            s_API->log(message);
            s_WarpedUnit = unit == view.Current ? 0u : unit;
            AreaWorld::PositionActor.withRegisters({ { blackout::GuestRegister::ESI, view.World + std::uint32_t(offsetof(AreaWorld, Player)) }, { blackout::GuestRegister::EBX, spawn.address() + std::uint32_t(offsetof(AreaSpawn, PositionAndHeading)) } });
            break;
        }
        case AreaAction::Load:
        case AreaAction::Unload:
            s_OverrideWorld = view.World;
            stream(view, request->Action == AreaAction::Load ? int(unit) : -1);
            break;
        }
    }
}
