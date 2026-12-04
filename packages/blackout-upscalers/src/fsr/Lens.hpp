#pragma once
#include <blackout/Upscaling.hpp>
#include <cmath>

namespace upscalers
{
    // What FSR asks of a camera.
    struct Lens
    {
        float Near, Far, FieldOfView; // the field of view vertical, in radians
    };

    // of a left-handed projection: z maps to Projection[10] + Projection[14] / z
    inline Lens lens(const blackout::SceneCamera& camera)
    {
        const float scale = camera.Projection[10], offset = camera.Projection[14];
        const float nearest = -offset / scale;
        return { nearest, scale > 1.f ? scale * nearest / (scale - 1.f) : 100000.f, 2.f * std::atan(1.f / camera.Projection[5]) };
    }
}
