#include "EnemyDirector.hpp"
#include "game/Placement.hpp"
#include "game/Viewpoint.hpp"
#include <algorithm>
#include <blackout/Context.hpp>
#include <blackout/GFunction.hpp>
#include <cmath>
#include <cstdio>
#include <utility>

namespace development
{
    EnemyDirector EnemyDirector::s_Instance;

    namespace
    {
        // above any score the game gives, including the points its scripts mark as targets
        constexpr float s_ForcedScore = 1e7f;
        // the score the game gives to no target at all
        constexpr float s_IgnoredScore = -1000.f;

        float apart(const std::array<float, 4>& a, const std::array<float, 4>& b)
        {
            return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
        }

        std::string behaviourName(std::uint32_t brain, std::uint32_t behaviour)
        {
            switch (behaviour ? behaviour - brain : 0)
            {
            case 0:
                return "holding fire";
            case 0x2D0:
                return "automatic bursts";
            case 0x3A0:
                return "single shots";
            case 0x410:
                return "rocket";
            case 0x4A0:
                return "sniping";
            default:
                return "sweeping fire";
            }
        }
    }

    bool EnemyDirector::initialize(const blackout::ModAPI& api)
    {
        auto& self = s_Instance;
        // the addresses belong to the US executable; elsewhere the tab explains why it is empty
        if (!api.ImageSHA1 || s_ActorImage != api.ImageSHA1)
            return true;
        if (!blackout::bindGuestMemory(api) || !Placement::initialize(api))
            return false;
        for (auto& forced : self.m_Forced) forced = NoTarget;
        self.m_ForcedIndex.fill(NoTarget);
        self.m_API = &api;
        return api.registerHook(EnemyBrain::Think, think, &self.m_Think) &&
               api.registerHook(EnemyBrain::Score, score, &self.m_Score) &&
               api.registerHook(SpawnRecord::Command, command, &self.m_Spawn);
    }

    bool EnemyDirector::available()
    {
        return s_Instance.m_API != nullptr;
    }

    void EnemyDirector::think(X86Context* cpu, std::uint8_t* base)
    {
        auto& self = s_Instance;
        const blackout::GPointer<EnemyBrain> brain(cpu->ecx);
        const auto index = brain->Index;
        const bool frozen = self.m_Freeze || (index < s_BrainCount && (self.m_Frozen & 1u << index));
        // dying and leaving characters still need their update
        if (!frozen || brain->Remove || !brain->Body || brain->Body->LifeState != Actor::Alive)
        {
            self.m_Think(cpu, base);
            return;
        }
        brain->Trigger = 0;
        cpu->esp += sizeof(std::uint32_t);
    }

    void EnemyDirector::score(X86Context* cpu, std::uint8_t* base)
    {
        auto& self = s_Instance;
        const blackout::GPointer<TargetRecord> record(cpu->edi);
        const auto list = *blackout::GPointer<std::uint32_t>(cpu->esp + sizeof(std::uint32_t));
        self.m_Score(cpu, base);
        const blackout::GPointer<EnemyBrain> brain(list - std::uint32_t(offsetof(EnemyBrain, Targets)));
        const auto index = brain->Index;
        if (record->ID < 0 || index >= s_BrainCount)
            return;
        const auto forced = self.m_Forced[index].load();
        if (record->ID == forced)
        {
            record->Score += s_ForcedScore;
            return;
        }
        if (!self.m_Ignore)
            return;
        const auto player = playerActor();
        if (player && record->ID == player->TargetID)
            record->Score = s_IgnoredScore;
    }

    void EnemyDirector::command(X86Context* cpu, std::uint8_t* base)
    {
        auto& self = s_Instance;
        if (!self.m_Replaying)
        {
            const blackout::GPointer<SpawnRecord> record(cpu->esi);
            const blackout::GPointer<std::uint32_t> stack(cpu->esp + sizeof(std::uint32_t));
            const auto game = *retail::Game::Current;
            SpawnTemplate seen{ {}, record.address(), record->ID, game ? game->Level : std::uint8_t{} };
            for (std::size_t i = 0; i < seen.Arguments.size(); ++i) seen.Arguments[i] = stack[i];
            self.m_Templates.remember(seen);
            if (self.m_Block)
            {
                // as the command answers when the game has no room: callee cleans its arguments
                cpu->eax = 0;
                cpu->esp += std::uint32_t((1 + SpawnRecord::ArgumentCount) * sizeof(std::uint32_t));
                return;
            }
        }
        self.m_Spawn(cpu, base);
    }

    blackout::GPointer<EnemyBrain> EnemyDirector::brain(unsigned index) const
    {
        const auto manager = *AIManager::Current;
        if (!manager || index >= s_BrainCount)
            return {};
        const blackout::GPointer<EnemyBrain> brain(manager.address() + std::uint32_t(offsetof(AIManager, Brains) + index * sizeof(EnemyBrain)));
        if (!brain->InUse || brain->Kind != EnemyBrain::Artificial || !brain->Body || brain->Body->Brain != brain)
            return {};
        return brain;
    }

    EnemySnapshot EnemyDirector::inspect()
    {
        EnemySnapshot view;
        view.Result = m_Result;
        for (const auto& known : m_Templates.all())
            view.Spawnable.push_back(known.Arguments[SpawnRecord::Type]);
        const auto player = playerActor();
        for (unsigned i = 0; i < s_BrainCount; ++i)
        {
            const auto found = brain(i);
            const auto body = found ? found->Body : blackout::GPointer<Actor>{};
            if (!found)
                continue;
            auto& enemy = view.Enemies.emplace_back();
            enemy.Index = i;
            enemy.Body = body.address();
            enemy.Type = found->Type;
            enemy.Life = body->LifeState;
            enemy.Health = body->Health;
            enemy.Distance = player ? apart(player->Position, body->Position) : 0;
            enemy.Frozen = (m_Frozen & 1u << i) != 0;
            enemy.Forced = m_ForcedIndex[i];
            enemy.Behaviour = behaviourName(found.address(), found->Behaviour);
            const auto depth = std::min<std::uint32_t>(found->Depth, std::uint32_t(found->States.size()));
            for (unsigned level = 0; level < depth; ++level)
            {
                char state[8];
                std::snprintf(state, sizeof(state), "%s%02X", level ? " > " : "", unsigned(found->States[level]));
                enemy.States += state;
            }
            const auto selected = found->Selected;
            enemy.TargetName = "nobody";
            if (selected < 0 || selected >= int(s_TargetCount))
                continue;
            const auto& record = found->Targets[selected];
            enemy.Target = record.ID;
            enemy.Visible = record.Visible != 0;
            enemy.TargetName = "a point";
            if (player && record.ID == player->TargetID)
                enemy.TargetName = "you";
            for (unsigned other = 0; other < s_BrainCount; ++other)
                if (const auto candidate = brain(other); candidate && candidate->Body->TargetID == record.ID)
                    enemy.TargetName = "#" + std::to_string(other + 1) + " " + characterName(candidate->Type);
        }
        return view;
    }

    // Keeps choices tied to the characters they were made for, and keeps a hand-set target in the enemy's memory.
    void EnemyDirector::reconcile()
    {
        for (unsigned i = 0; i < s_BrainCount; ++i)
        {
            const auto found = brain(i);
            const auto body = found ? found->Body.address() : 0u;
            if (m_Bodies[i] != body)
            {
                // another character took the slot
                m_Bodies[i] = body;
                m_Frozen &= ~(1u << i);
                m_Forced[i] = NoTarget;
                m_ForcedIndex[i] = NoTarget;
                for (unsigned other = 0; other < s_BrainCount; ++other)
                    if (m_ForcedIndex[other] == std::int32_t(i))
                    {
                        m_Forced[other] = NoTarget;
                        m_ForcedIndex[other] = NoTarget;
                    }
            }
            if (!found || m_ForcedIndex[i] == NoTarget)
                continue;
            const auto victim = victimOf(found, m_ForcedIndex[i]);
            if (!victim || victim->LifeState != Actor::Alive)
            {
                m_Forced[i] = NoTarget;
                m_ForcedIndex[i] = NoTarget;
                continue;
            }
            m_Forced[i] = victim->TargetID;
            if (std::ranges::find(found->Targets, victim->TargetID, &TargetRecord::ID) == found->Targets.end())
                remember(found, victim);
        }
    }

    void EnemyDirector::update(bool gameplay)
    {
        auto& self = s_Instance;
        if (!self.m_API)
            return;
        std::vector<std::function<void()>> commands;
        {
            std::lock_guard lock(self.m_Mutex);
            commands.swap(self.m_Commands);
        }
        if (gameplay)
        {
            self.reconcile();
            for (const auto& command : commands) command();
        }
        // the menu is the only reader
        if (!FreeCamera::panelOpen())
            return;
        auto view = gameplay ? self.inspect() : EnemySnapshot{};
        std::lock_guard lock(self.m_Mutex);
        self.m_Snapshot = std::move(view);
    }

    void EnemyDirector::clear()
    {
        auto& self = s_Instance;
        self.m_Templates.clear();
        self.m_Frozen = 0;
        for (auto& forced : self.m_Forced) forced = NoTarget;
        self.m_ForcedIndex.fill(NoTarget);
        self.m_Bodies = {};
        std::lock_guard lock(self.m_Mutex);
        self.m_Commands.clear();
        self.m_Snapshot = {};
        self.m_Result.clear();
    }

    EnemySnapshot EnemyDirector::snapshot()
    {
        std::lock_guard lock(s_Instance.m_Mutex);
        return s_Instance.m_Snapshot;
    }

    bool EnemyDirector::blockingSpawns()
    {
        return s_Instance.m_Block;
    }

    void EnemyDirector::blockSpawns(bool blocked)
    {
        s_Instance.m_Block = blocked;
    }

    bool EnemyDirector::frozen()
    {
        return s_Instance.m_Freeze;
    }

    void EnemyDirector::freeze(bool frozen)
    {
        s_Instance.m_Freeze = frozen;
    }

    bool EnemyDirector::ignoringPlayer()
    {
        return s_Instance.m_Ignore;
    }

    void EnemyDirector::ignorePlayer(bool ignore)
    {
        s_Instance.m_Ignore = ignore;
    }

    void EnemyDirector::post(std::function<void()> command)
    {
        std::lock_guard lock(m_Mutex);
        if (m_API && m_Commands.size() < 64)
            m_Commands.push_back(std::move(command));
    }

    void EnemyDirector::postFor(unsigned index, std::uint32_t body, std::function<void(blackout::GPointer<EnemyBrain>)> command)
    {
        post([this, index, body, command = std::move(command)]
        {
            if (const auto found = brain(index); found && found->Body.address() == body)
                command(found);
        });
    }

    void EnemyDirector::freezeOne(unsigned index, std::uint32_t body, bool frozen)
    {
        s_Instance.postFor(index, body, [frozen](blackout::GPointer<EnemyBrain> brain)
        {
            const auto bit = 1u << brain->Index;
            if (frozen)
                s_Instance.m_Frozen |= bit;
            else
                s_Instance.m_Frozen &= ~bit;
        });
    }

    blackout::GPointer<Actor> EnemyDirector::victimOf(blackout::GPointer<EnemyBrain> attacker, std::int32_t otherIndex) const
    {
        blackout::GPointer<Actor> victim;
        if (otherIndex == PlayerTarget)
            victim = playerActor();
        else if (otherIndex >= 0)
            if (const auto other = brain(unsigned(otherIndex)); other && other != attacker)
                victim = other->Body;
        return victim && victim->TargetID >= 0 ? victim : blackout::GPointer<Actor>{};
    }

    bool EnemyDirector::remember(blackout::GPointer<EnemyBrain> found, blackout::GPointer<Actor> victim)
    {
        // the game refuses to remember a member of the same group, so the victim leaves it for the call
        struct Group
        {
            blackout::GPointer<Actor> Victim;
            std::uint32_t Original;

            ~Group()
            {
                Victim->Group = Original;
            }
        } const group{ victim, victim->Group };

        if (victim->Group == found->Body->Group)
            victim->Group = group.Original ^ 1u;
        const blackout::GFunction<std::int32_t(std::uint32_t, std::int32_t, std::uint32_t)> add{ EnemyBrain::Remember };
        return add(found.address() + std::uint32_t(offsetof(EnemyBrain, Targets)), victim->TargetID, 1u) >= 0;
    }

    void EnemyDirector::retarget(blackout::GPointer<EnemyBrain> found, std::int32_t otherIndex)
    {
        const auto index = found->Index;
        if (index >= s_BrainCount)
            return;
        m_Forced[index] = NoTarget;
        m_ForcedIndex[index] = NoTarget;
        if (otherIndex == NoTarget)
            return;
        const auto victim = victimOf(found, otherIndex);
        if (!victim)
        {
            m_Result = "That target is gone.";
            return;
        }
        m_Forced[index] = victim->TargetID;
        m_ForcedIndex[index] = otherIndex;
        m_Result = remember(found, victim) ? "Target set." : "The enemy did not accept that target yet.";
    }

    void EnemyDirector::target(unsigned index, std::uint32_t body, std::int32_t otherIndex)
    {
        s_Instance.postFor(index, body, [otherIndex](blackout::GPointer<EnemyBrain> brain)
        {
            s_Instance.retarget(brain, otherIndex);
        });
    }

    void EnemyDirector::bring(unsigned index, std::uint32_t body)
    {
        s_Instance.postFor(index, body, [](blackout::GPointer<EnemyBrain> brain)
        {
            Viewpoint view;
            const auto player = playerActor();
            if (!Viewpoint::read(view) || !player)
                return;
            const float height = FreeCamera::flying() ? view.Position[1] - 1.7f : player->Position[1];
            Placement::move(brain->Body, view.ahead(6.f, height), view.heading() + 3.14159265f);
        });
    }

    void EnemyDirector::visit(unsigned index, std::uint32_t body)
    {
        s_Instance.postFor(index, body, [](blackout::GPointer<EnemyBrain> brain)
        {
            Viewpoint view;
            const auto player = playerActor();
            if (!Viewpoint::read(view) || !player)
                return;
            const auto& at = brain->Body->Position;
            const float length = std::max(.001f, std::hypot(view.Forward[0], view.Forward[2]));
            Placement::move(player, { at[0] - 4.f * view.Forward[0] / length, at[1], at[2] - 4.f * view.Forward[2] / length }, view.heading());
        });
    }

    void EnemyDirector::heal(unsigned index, std::uint32_t body)
    {
        s_Instance.postFor(index, body, [](blackout::GPointer<EnemyBrain> brain)
        {
            if (brain->Body->LifeState == Actor::Alive)
                brain->Body->Health = 100.f; // what the game gives a new character
        });
    }

    void EnemyDirector::remove(unsigned index, std::uint32_t body)
    {
        s_Instance.postFor(index, body, [](blackout::GPointer<EnemyBrain> brain)
        {
            brain->Remove = 1;
        });
    }

    void EnemyDirector::removeAll()
    {
        s_Instance.post([]
        {
            for (unsigned i = 0; i < s_BrainCount; ++i)
                // the squad stays: types below the first enemy
                if (const auto found = s_Instance.brain(i); found && found->Type >= 0x24)
                    found->Remove = 1;
        });
    }

    void EnemyDirector::spawn(std::uint32_t type, unsigned count, float distance, bool atCameraHeight)
    {
        s_Instance.post([type, count, distance, atCameraHeight]
        {
            auto& self = s_Instance;
            Viewpoint view;
            const auto player = playerActor();
            if (!Viewpoint::read(view) || !player)
                return;
            const float height = atCameraHeight ? view.Position[1] - 1.7f : player->Position[1] + .1f;
            const auto centre = view.ahead(distance, height);
            const float length = std::max(.001f, std::hypot(view.Forward[0], view.Forward[2]));
            const std::array<float, 2> side{ view.Forward[2] / length, -view.Forward[0] / length };
            unsigned made = 0;

            struct Replay
            {
                bool& Flag;

                ~Replay()
                {
                    Flag = false;
                }
            } replay{ self.m_Replaying };

            self.m_Replaying = true;
            for (unsigned i = 0; i < count; ++i)
            {
                const float offset = 1.5f * (float(i) - float(count - 1) / 2);
                if (!self.m_Templates.spawn(type, { centre[0] + side[0] * offset, centre[1], centre[2] + side[1] * offset }))
                    break;
                ++made;
            }
            char result[96];
            std::snprintf(result, sizeof(result), made == count ? "Spawned %u." : "Spawned %u of %u: the game has no room or no longer has that type.", made, count);
            self.m_Result = result;
            self.m_API->log(result);
        });
    }
}
