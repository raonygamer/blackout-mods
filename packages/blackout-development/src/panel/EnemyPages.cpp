#include "EnemyPages.hpp"
#include <algorithm>
#include <cstdio>

namespace development
{
    namespace
    {
        constexpr float s_Nearest = 2.f, s_Farthest = 60.f;
        constexpr unsigned s_Group = 8;

        std::string describe(const EnemyView& enemy)
        {
            char text[96];
            std::snprintf(text, sizeof(text), "#%u %s  %s  %.0f m", enemy.Index + 1, characterName(enemy.Type), enemy.Life == Actor::Alive ? "" : "(down)", enemy.Distance);
            return text;
        }
    }

    void EnemyPages::enemies(MenuSheet& sheet, const EnemySnapshot& view, bool ready)
    {
        ready = ready && EnemyDirector::available();
        sheet.header("EVERYONE");
        sheet.toggle("Freeze all AI", "Characters stop thinking, aiming and firing.", EnemyDirector::frozen(), ready, EnemyDirector::freeze);
        sheet.toggle("AI ignores me", "Enemies stop choosing you as a target, unless you set it by hand.", EnemyDirector::ignoringPlayer(), ready, EnemyDirector::ignorePlayer);
        sheet.button("Remove all enemies", "Takes every enemy out of the level. Your squad stays.", ready, []
        {
            EnemyDirector::removeAll();
            return false;
        });
        sheet.header("SELECTED CHARACTER");
        std::vector<std::string> names;
        std::size_t selected = 0;
        for (std::size_t i = 0; i < view.Enemies.size(); ++i)
        {
            names.push_back(describe(view.Enemies[i]));
            if (view.Enemies[i].Index == m_Chosen)
                selected = i;
        }
        std::vector<unsigned> indices;
        for (const auto& enemy : view.Enemies) indices.push_back(enemy.Index);
        sheet.choice("Character", "Every character the game's AI is running, up to 16.", std::move(names), selected, ready, [this, indices](std::size_t choice)
        {
            if (choice < indices.size())
                m_Chosen = indices[choice];
        });
        if (view.Enemies.empty())
            return;
        const auto& enemy = view.Enemies[selected];
        m_Chosen = enemy.Index;
        const auto index = enemy.Index;
        const auto body = enemy.Body;
        char health[24];
        std::snprintf(health, sizeof(health), "%.0f", enemy.Health);
        sheet.info("Health", health);
        sheet.info("Targets", enemy.TargetName + (enemy.Target < 0 ? "" : enemy.Visible ? " (in sight)"
                                                                                        : " (out of sight)"));
        sheet.info("Firing", enemy.Behaviour);
        sheet.info("State stack", enemy.States.empty() ? "empty" : enemy.States, "The AI's behaviour states, outermost first. Numbers from the game's table of 74.");
        sheet.toggle("Freeze this one", "Only this character stops.", enemy.Frozen, ready, [index, body](bool frozen)
        {
            EnemyDirector::freezeOne(index, body, frozen);
        });
        std::vector<std::string> targets{ "its own choice", "me" };
        std::vector<std::int32_t> values{ EnemyDirector::NoTarget, EnemyDirector::PlayerTarget };
        for (const auto& other : view.Enemies)
            if (other.Index != index && other.Life == Actor::Alive)
            {
                targets.push_back(describe(other));
                values.push_back(std::int32_t(other.Index));
            }
        std::size_t forced = 0;
        for (std::size_t i = 0; i < values.size(); ++i)
            if (values[i] == enemy.Forced)
                forced = i;
        sheet.choice("Set target", "Makes this character go after someone, including another AI.", std::move(targets), forced, ready, [index, body, values](std::size_t choice)
        {
            if (choice < values.size())
                EnemyDirector::target(index, body, values[choice]);
        });
        sheet.button("Bring in front of the camera", "Moves the character six metres ahead of the view.", ready, [index, body]
        {
            EnemyDirector::bring(index, body);
            return false;
        });
        sheet.button("Go to this character", "Moves you four metres short of it, looking the way the camera does.", ready, [index, body]
        {
            EnemyDirector::visit(index, body);
            return true;
        });
        sheet.button("Restore health", "", ready, [index, body]
        {
            EnemyDirector::heal(index, body);
            return false;
        });
        sheet.button("Remove", "Takes this character out of the level.", ready, [index, body]
        {
            EnemyDirector::remove(index, body);
            return false;
        });
    }

    void EnemyPages::spawner(MenuSheet& sheet, const EnemySnapshot& view, bool ready)
    {
        ready = ready && EnemyDirector::available();
        sheet.header("CHARACTERS");
        std::vector<std::string> names;
        std::size_t selected = 0;
        for (std::size_t i = 0; i < view.Spawnable.size(); ++i)
        {
            names.push_back(characterName(view.Spawnable[i]));
            if (view.Spawnable[i] == m_Type)
                selected = i;
        }
        if (!view.Spawnable.empty())
            m_Type = view.Spawnable[selected];
        const auto types = view.Spawnable;
        sheet.choice("Type", "Only types this level has asked for since it loaded can be spawned.", std::move(names), selected, ready, [this, types](std::size_t choice)
        {
            if (choice < types.size())
                m_Type = types[choice];
        });
        std::vector<std::string> counts;
        for (unsigned i = 1; i <= s_Group; ++i) counts.push_back(std::to_string(i));
        sheet.choice("How many", "They appear side by side.", std::move(counts), m_Count - 1, ready, [this](std::size_t choice)
        {
            m_Count = unsigned(choice) + 1;
        });
        char distance[24];
        std::snprintf(distance, sizeof(distance), "%.0f m", m_Distance);
        sheet.slider("Distance", distance, "How far ahead of the view.", (m_Distance - s_Nearest) / (s_Farthest - s_Nearest), ready, [this](float fraction)
        {
            m_Distance = s_Nearest + (s_Farthest - s_Nearest) * fraction;
        });
        sheet.toggle("Spawn at camera height", "Off puts them at your floor height. Turn on to aim at another floor with the free camera.", m_CameraHeight, ready, [this](bool value)
        {
            m_CameraHeight = value;
        });
        sheet.button("Spawn (G while flying)", "The game allows 16 AI characters at once, squad included.", ready && !view.Spawnable.empty(), [this]
        {
            spawnChosen();
            return false;
        });
        sheet.toggle("Block the level's own spawns", "New characters the level asks for do not appear, but their types still become spawnable. Mission progress may stall.", EnemyDirector::blockingSpawns(), ready, EnemyDirector::blockSpawns);
    }

    void EnemyPages::spawnChosen() const
    {
        if (m_Type)
            EnemyDirector::spawn(m_Type, m_Count, m_Distance, m_CameraHeight);
    }
}
