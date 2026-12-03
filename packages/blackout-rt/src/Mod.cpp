#include "render/Renderer.hpp"
#include "scene/LevelScene.hpp"
#include "settings/Settings.hpp"
#include <blackout/Context.hpp>
#include <blackout/LocalizationAssets.hpp>
#include <blackout/ModAPI.hpp>
#include <memory>
#include <string>

namespace
{
    // the game's camera begin update, run on the game thread before each view is drawn
    constexpr std::uint32_t s_CameraBegin = 0x2B830;
    std::unique_ptr<rt::LevelScene> s_Scene;
    std::unique_ptr<rt::Renderer> s_Renderer;
    blackout::GuestFunction s_Begin{};

    void cameraBegin(X86Context* cpu, std::uint8_t* base)
    {
        if (rt::Settings::options().Enabled)
            s_Scene->update();
        else
            s_Scene->clear();
        s_Begin(cpu, base);
    }

    constexpr blackout::ScenePass s_Pass{ [](const blackout::SceneFrame& frame)
    {
        s_Renderer->record(frame, s_Scene->meshes(), rt::Settings::options());
    } };
}

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char*)
{
    if (!blackout::compatible(api))
        return false;
    s_Scene = std::make_unique<rt::LevelScene>(*api);
    s_Renderer = std::make_unique<rt::Renderer>();
    return blackout::LocalizationAssets::publish(*api, "assets/translations/menu.json") && rt::Settings::publish(*api, *s_Renderer) &&
           api->registerHook(s_CameraBegin, cameraBegin, &s_Begin) && api->publishService((std::string(blackout::ScenePassPrefix) + "50.blackout-rt").c_str(), &s_Pass);
}
