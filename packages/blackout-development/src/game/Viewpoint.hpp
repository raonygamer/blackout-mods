#pragma once
#include "debug/FreeCamera.hpp"
#include <cmath>

namespace development
{
    struct Viewpoint
    {
        std::array<float, 3> Position, Forward;

        // The camera the player is looking through, free or not.
        static bool read(Viewpoint& view)
        {
            const blackout::GPointer<GameCamera> camera(FreeCamera::current());
            if (!camera || !camera->Render || !camera->Render->Frame)
                return false;
            const auto& local = camera->Render->Frame->Local;
            view = { local.Position.Direction, local.Forward.Direction };
            return true;
        }

        float heading() const
        {
            return std::atan2(Forward[0], Forward[2]);
        }

        // distance along the ground in the direction of view
        std::array<float, 3> ahead(float distance, float height) const
        {
            const float length = std::hypot(Forward[0], Forward[2]);
            const float scale = length > .001f ? distance / length : 0;
            return { Position[0] + Forward[0] * scale, height, Position[2] + Forward[2] * scale };
        }
    };
}
