// World space normal and view depth of every signal texel, from the game's depth. Depth 0 marks sky.
// The normal's length is how far it can be trusted: geometry a pixel or two wide shows no direction.
#include "Effect.hlsli"

RWTexture2D<float4> Guides : register(u0);

// view space position of a pixel, with a depth far beyond everything for sky
float3 viewPosition(float2 pixel)
{
    const float stored = storedDepth(int2(pixel), 0);
    const float depth = isSky(stored) ? 1e7 : viewDepth(stored);
    return viewRay(pixel) * depth;
}

// How far, in metres of depth, a surface through the two pixels to one side of the centre misses it.
// The reciprocal of depth changes linearly across the screen over a plane.
float miss(float centre, float near, float far)
{
    const float reciprocal = 2 / near - 1 / far;
    return reciprocal > 0 ? abs(1 / reciprocal - centre) : 1e7;
}

// the step across a pixel on the side that continues its surface better, and how badly that side does
float3 tangent(float2 pixel, float3 centre, float2 axis, out float error)
{
    const float3 ahead = viewPosition(pixel + axis), behind = viewPosition(pixel - axis);
    const float aheadMiss = miss(centre.z, ahead.z, viewPosition(pixel + 2 * axis).z);
    const float behindMiss = miss(centre.z, behind.z, viewPosition(pixel - 2 * axis).z);
    error = min(aheadMiss, behindMiss);
    return aheadMiss < behindMiss ? ahead - centre : centre - behind;
}

[RootSignature(EFFECT_ROOT)]
[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if (!inside(id.xy))
        return;
    const float2 pixel = texelPixel(id.xy);
    if (isSky(storedDepth(int2(pixel), 0)))
    {
        Guides[id.xy] = 0;
        return;
    }
    const float3 centre = viewPosition(pixel);
    float2 error;
    const float3 down = tangent(pixel, centre, float2(0, 1), error.y);
    const float3 across = tangent(pixel, centre, float2(1, 0), error.x);
    float3 normal = normalize(cross(down, across));
    if (dot(normal, centre) > 0)
        normal = -normal;
    // full trust within the tolerance, none from twice it on, where the surface is taken to face the camera
    const float trust = saturate(2 - max(error.x, error.y) / (0.01 + centre.z * 0.001));
    normal = lerp(-normalize(centre), normal, trust);
    Guides[id.xy] = float4(normalize(worldDirection(normal)) * max(trust, s_LeastTrust), centre.z);
}
