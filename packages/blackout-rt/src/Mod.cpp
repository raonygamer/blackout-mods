#include "lighting/FlatLightmaps.hpp"
#include "render/Renderer.hpp"
#include "scene/LevelScene.hpp"
#include "settings/Settings.hpp"
#include <blackout/Context.hpp>
#include <blackout/LocalizationAssets.hpp>
#include <blackout/ModAPI.hpp>
#include <blackout/PreviewPass.hpp>
#include <memory>
#include <string>

namespace
{
    // run on the game thread before each view is drawn
    constexpr char s_CameraBegin[] = "Camera_BeginUpdate";
    std::unique_ptr<rt::LevelScene> s_Scene;
    std::unique_ptr<rt::Renderer> s_Renderer;
    // the menus' views of levels keep structures and history of their own
    std::unique_ptr<rt::Renderer> s_Preview;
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

    constexpr blackout::PreviewPass s_PreviewPass{ [](const blackout::PreviewFrame& frame)
    {
        s_Preview->record(frame, rt::Settings::options());
    } };
}

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char*)
{
    if (!blackout::compatible(api))
        return false;
    s_Scene = std::make_unique<rt::LevelScene>(*api);
    s_Renderer = std::make_unique<rt::Renderer>();
    s_Preview = std::make_unique<rt::Renderer>();
    const auto* camera = api->findSymbol(s_CameraBegin);
    return camera && blackout::LocalizationAssets::publish(*api, "assets/translations/menu.json") && rt::FlatLightmaps::publish(*api) && rt::Settings::publish(*api, *s_Renderer) &&
           api->registerHook(camera->GuestAddress, cameraBegin, &s_Begin) && api->publishService((std::string(blackout::ScenePassPrefix) + "50.blackout-rt").c_str(), &s_Pass) &&
           api->publishService((std::string(blackout::PreviewPassPrefix) + "50.blackout-rt").c_str(), &s_PreviewPass);
}

BLACKOUT_EXPORT void BlackoutUnload()
{
    rt::FlatLightmaps::release();
}
