#include "DevMenu.hpp"
#include "arena/ChessboardSkin.hpp"
#include "arena/FlatArena.hpp"
#include "debug/FreeCamera.hpp"
#include "debug/PickupCatalog.hpp"
#include "mission/MissionSelection.hpp"
#include "player/PlayerTools.hpp"
#include <cstdio>

namespace development
{
    DevMenu DevMenu::s_Instance;

    namespace
    {
        constexpr std::array s_Tabs{ "Camera", "Player", "Enemies", "Spawn", "World" };
        constexpr std::array s_Categories{ "Health", "Ammunition", "Weapons", "Objective items", "Suppressors" };
        constexpr const char* s_FlightHelp = "WASD + mouse to fly. Space/Ctrl move vertically. Shift moves four times faster.";
        constexpr const char* s_PickupHelp = "Spawns three units ahead of the camera. A full pool recycles a pickup.";
        constexpr float s_Slowest = .5f, s_Fastest = 80.f;
    }

    bool DevMenu::publish(const blackout::ModAPI& api)
    {
        auto& self = s_Instance;
        self.m_API = &api;
        blackout::ServiceRef<blackout::ServiceDirectory> directory(api, blackout::ServiceDirectoryService);
        if (!directory)
            return false;
        self.m_Directory = &*directory;
        self.m_Panels = { api, blackout::HUDPanelsService };
        self.m_Tabs = { api, blackout::HUDTabPanelsService };
        static constexpr blackout::HUDLayer s_Layer{ visible, draw };
        if (self.m_Panels && self.m_Tabs && api.publishService("hud.layer.blackout-development", &s_Layer))
            return true;
        release();
        return false;
    }

    void DevMenu::release()
    {
        s_Instance.m_Panels.reset();
        s_Instance.m_Tabs.reset();
    }

    void DevMenu::requestSpawn()
    {
        s_Instance.m_SpawnRequested = true;
    }

    bool DevMenu::visible()
    {
        const bool panel = FreeCamera::panelOpen();
        if (!panel)
            s_Instance.m_States = {};
        return panel || FreeCamera::flying();
    }

    void DevMenu::draw(const blackout::HUDCanvas& canvas)
    {
        auto& self = s_Instance;
        if (self.m_SpawnRequested.exchange(false))
            self.m_Enemies.spawnChosen();
        if (!FreeCamera::panelOpen())
        {
            self.m_Panels->notice(canvas, "F6: return to player   |   F7: debug menu   |   G: spawn   |   X: freeze AI", s_FlightHelp);
            return;
        }
        PickupCatalog::visit(static_cast<unsigned>(self.m_Kind), const_cast<blackout::HUDCanvas*>(&canvas), [](void* context, const blackout::PickupView& view)
        {
            s_Instance.show(*static_cast<const blackout::HUDCanvas*>(context), view);
        });
    }

    void DevMenu::camera(bool ready)
    {
        m_Sheet.header("FREE CAMERA");
        m_Sheet.toggle("Fly camera (F6)", s_FlightHelp, FreeCamera::flying(), ready, FreeCamera::setFlying);
        const float speed = FreeCamera::speed();
        char value[24];
        std::snprintf(value, sizeof(value), "%.1f m/s", speed);
        m_Sheet.slider("Flight speed", value, s_FlightHelp, (speed - s_Slowest) / (s_Fastest - s_Slowest), ready, [](float fraction)
        {
            FreeCamera::setSpeed(s_Slowest + (s_Fastest - s_Slowest) * fraction);
        });
        m_Sheet.button("Move me to the camera", "Puts your feet below the view and leaves the free camera.", ready && PlayerTools::available(), []
        {
            PlayerTools::travelToCamera();
            return false;
        });
    }

    void DevMenu::player(bool ready)
    {
        ready = ready && PlayerTools::available();
        const auto view = PlayerTools::view();
        m_Sheet.header("CHEATS");
        m_Sheet.toggle("Invulnerable", "Enemy hits do no damage.", PlayerTools::invulnerable(), ready, PlayerTools::setInvulnerable);
        m_Sheet.toggle("Endless ammunition", "The weapon in your hands never counts down.", PlayerTools::endlessAmmunition(), ready, PlayerTools::setEndlessAmmunition);
        m_Sheet.button("Restore health", "Back to the most health seen in this level.", ready, []
        {
            PlayerTools::heal();
            return false;
        });
        m_Sheet.header("STATUS");
        char health[48], position[64];
        std::snprintf(health, sizeof(health), "%.0f / %.0f", view.Health, view.MaximumHealth);
        std::snprintf(position, sizeof(position), "%.1f   %.1f   %.1f", view.Position[0], view.Position[1], view.Position[2]);
        m_Sheet.info("Health", view.Present ? health : "unavailable");
        m_Sheet.info("Position", view.Present ? position : "unavailable");
    }

    void DevMenu::pickups(const blackout::PickupView& view, bool ready)
    {
        m_Sheet.header("PICKUPS");
        m_Sheet.choice("Pickup category", s_PickupHelp, { s_Categories.begin(), s_Categories.end() }, m_Kind, true, [this](std::size_t choice)
        {
            m_Kind = choice;
            m_Variant = 0;
        });
        std::vector<std::string> names;
        std::vector<unsigned> variants;
        std::size_t selected = 0;
        for (std::size_t i = 0; i < view.Count; ++i)
        {
            names.push_back(view.Choices[i].Label);
            variants.push_back(view.Choices[i].Variant);
            if (view.Choices[i].Variant == m_Variant)
                selected = i;
        }
        if (view.Count)
            m_Variant = view.Choices[selected].Variant;
        const bool spawn = ready && view.Count && !view.Pending;
        m_Sheet.choice("Pickup", s_PickupHelp, std::move(names), selected, spawn, [this, variants](std::size_t choice)
        {
            if (choice < variants.size())
                m_Variant = variants[choice];
        });
        const auto generation = view.Generation;
        m_Sheet.button("Spawn pickup in front of camera", s_PickupHelp, spawn, [this, generation]
        {
            PickupCatalog::request(static_cast<unsigned>(m_Kind), m_Variant, generation);
            return false;
        });
    }

    void DevMenu::world(bool ready)
    {
        m_Sheet.header("CHESSBOARD ARENA");
        m_Sheet.toggle("Flat empty map (experimental)", "Hides the level and its collision and puts a chessboard floor at your feet. Props and sky stay.", FlatArena::enabled(), ready && FlatArena::available(), [](bool enabled)
        {
            if (enabled)
            {
                ChessboardSkin::setEnabled(true);
                EnemyDirector::blockSpawns(true);
                EnemyDirector::removeAll();
            }
            FlatArena::setEnabled(enabled);
        });
        static constexpr const char* s_SkinHelp = "Repaints level textures as a chessboard. The first time reads the disc.";
        m_Sheet.toggle("Chessboard textures", s_SkinHelp, ChessboardSkin::enabled(), ChessboardSkin::available(), ChessboardSkin::setEnabled);
        m_Sheet.button("Restart mission as an empty arena", "Reloads this mission with chessboard textures and its characters blocked. Unsaved progress is lost.", ready && EnemyDirector::available() && MissionSelection::available(), []
        {
            ChessboardSkin::setEnabled(true);
            EnemyDirector::blockSpawns(true);
            return MissionSelection::restart();
        });
        m_Sheet.button("Leave arena mode", "Restores textures and lets the level spawn again. Reload to get its characters back.", ChessboardSkin::enabled() || EnemyDirector::blockingSpawns() || FlatArena::enabled(), []
        {
            FlatArena::setEnabled(false);
            ChessboardSkin::setEnabled(false);
            EnemyDirector::blockSpawns(false);
            return false;
        });
        m_Sheet.header("MISSION AREAS");
        const auto areas = m_Sheet.rows().size();
        m_Areas.append(m_Sheet.rows(), ready);
        m_Sheet.handle(areas, [this](std::size_t row, const blackout::PanelResult& result)
        {
            return m_Areas.apply(result, row);
        });
        m_Sheet.header("MISSIONS AND MOD TOOLS");
        const auto actions = m_Sheet.rows().size();
        m_Actions.append(*m_API, *m_Directory, m_Sheet.rows(), ready);
        m_Sheet.handle(actions, [this](std::size_t row, const blackout::PanelResult& result)
        {
            return m_Actions.apply(*m_API, row, result);
        });
    }

    const char* DevMenu::status(const EnemySnapshot& enemies, const blackout::PickupView& pickups, bool ready)
    {
        if (!ready)
            return "Controls become available during gameplay.";
        if ((m_Tab == Enemies || m_Tab == Spawn) && !EnemyDirector::available())
            return "AI tools need the US executable.";
        if (m_Tab == World && ChessboardSkin::preparing())
            return "Reading the disc's textures for the chessboard...";
        if (m_Tab == World && m_Areas.status(m_Status, sizeof(m_Status)))
            return m_Status;
        const char* feedback = pickups.Result == 1 ? "Pickup spawned." : pickups.Result == -1 ? "Pickup unavailable."
                                                                     : pickups.Result == -2   ? "The game could not allocate or recycle a pickup."
                                                                                              : "";
        std::snprintf(m_Status, sizeof(m_Status), "Q/E: switch tab   AI %zu/%u   %s %s", enemies.Enemies.size(), s_BrainCount, enemies.Result.c_str(), feedback);
        return m_Status;
    }

    void DevMenu::show(const blackout::HUDCanvas& canvas, const blackout::PickupView& view)
    {
        const bool ready = FreeCamera::current() != 0;
        const auto enemies = EnemyDirector::snapshot();
        m_Sheet.clear();
        switch (m_Tab)
        {
        case Camera:
            camera(ready);
            break;
        case Player:
            player(ready);
            break;
        case Enemies:
            m_Enemies.enemies(m_Sheet, enemies, ready);
            break;
        case Spawn:
            m_Enemies.spawner(m_Sheet, enemies, ready);
            pickups(view, ready);
            break;
        default:
            world(ready);
            break;
        }
        auto& rows = m_Sheet.rows();
        const blackout::PanelTabs tabs{ s_Tabs.data(), s_Tabs.size(), m_Tab };
        const blackout::PanelView page{ "Development (F7)", rows.data(), rows.size(), status(enemies, view, ready) };
        const auto result = m_Tabs->draw(canvas, tabs, page, m_States[m_Tab]);
        using enum blackout::PanelEvent;
        if (result.Event == None)
            return;
        if (result.Event == Close)
            FreeCamera::setPanel(false);
        else if (result.Event == Tab)
        {
            if (result.Choice < TabCount)
            {
                // the next tab starts sampling afresh, so a held key or button does not repeat into it
                m_Tab = result.Choice;
                m_States[m_Tab].Sampled = false;
                m_States[m_Tab].Expanded = false;
            }
        }
        else if (m_Sheet.apply(result))
        {
            FreeCamera::setFlying(false);
            FreeCamera::setPanel(false);
        }
    }
}
