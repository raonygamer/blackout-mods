#pragma once
#include "SpawnTemplates.hpp"
#include <atomic>
#include <blackout/ModAPI.hpp>
#include <functional>
#include <mutex>
#include <string>

namespace development
{
    struct EnemyView
    {
        unsigned Index{};
        std::uint32_t Body{}, Type{}, Life{};
        std::int32_t Target{ -1 }; // in the AI's table of targets
        std::int32_t Forced{ -1 }; // PlayerTarget, NoTarget or a brain index
        float Health{}, Distance{};
        bool Visible{}, Frozen{};
        std::string States, Behaviour, TargetName;
    };

    struct EnemySnapshot
    {
        std::vector<EnemyView> Enemies;
        std::vector<std::uint32_t> Spawnable; // character types
        std::string Result;
    };

    // Inspects and commands the game's AI. The game thread owns every guest access: the menu reads a snapshot
    // and queues what it wants done.
    class EnemyDirector
    {
    public:
        static constexpr std::int32_t PlayerTarget = -2, NoTarget = -1;

        static bool initialize(const blackout::ModAPI& api);
        static void update(bool gameplay);
        static void clear();
        static bool available();
        static EnemySnapshot snapshot();

        static bool blockingSpawns();
        static void blockSpawns(bool blocked);
        static bool frozen();
        static void freeze(bool frozen);
        static bool ignoringPlayer();
        static void ignorePlayer(bool ignore);

        // enemies are named by brain index and character, so a command for one that has gone does nothing
        static void freezeOne(unsigned index, std::uint32_t body, bool frozen);
        static void target(unsigned index, std::uint32_t body, std::int32_t otherIndex); // or PlayerTarget, NoTarget
        static void bring(unsigned index, std::uint32_t body);
        static void visit(unsigned index, std::uint32_t body);
        static void heal(unsigned index, std::uint32_t body);
        static void remove(unsigned index, std::uint32_t body);
        static void removeAll();
        static void spawn(std::uint32_t type, unsigned count, float distance, bool atCameraHeight);

    private:
        static EnemyDirector s_Instance;
        const blackout::ModAPI* m_API{};
        blackout::GuestFunction m_Think{}, m_Score{}, m_Spawn{};
        SpawnTemplates m_Templates;
        std::atomic<bool> m_Block{}, m_Freeze{}, m_Ignore{};
        std::atomic<std::uint32_t> m_Frozen{};
        std::array<std::atomic<std::int32_t>, s_BrainCount> m_Forced{}; // target IDs, read while scoring
        std::array<std::int32_t, s_BrainCount> m_ForcedIndex{};
        std::array<std::uint32_t, s_BrainCount> m_Bodies{};
        bool m_Replaying{};
        std::mutex m_Mutex;
        std::vector<std::function<void()>> m_Commands;
        EnemySnapshot m_Snapshot;
        std::string m_Result;

        static void think(X86Context* cpu, std::uint8_t* base);
        static void score(X86Context* cpu, std::uint8_t* base);
        static void command(X86Context* cpu, std::uint8_t* base);
        void post(std::function<void()> command);
        void postFor(unsigned index, std::uint32_t body, std::function<void(blackout::GPointer<EnemyBrain>)> command);
        blackout::GPointer<EnemyBrain> brain(unsigned index) const;
        void retarget(blackout::GPointer<EnemyBrain> brain, std::int32_t otherIndex);
        void reconcile();
        blackout::GPointer<Actor> victimOf(blackout::GPointer<EnemyBrain> attacker, std::int32_t otherIndex) const;
        bool remember(blackout::GPointer<EnemyBrain> brain, blackout::GPointer<Actor> victim);
        EnemySnapshot inspect();
    };
}
