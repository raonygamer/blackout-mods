// World space normal and view depth of every signal texel, from the game's depth. Depth 0 marks sky.
#include "Effect.hlsli"

RWTexture2D<float4> Guides : register(u0);

// view space position of a pixel, with a depth far beyond everything for sky
float3 viewPosition(float2 pixel)
{
    const float stored = storedDepth(int2(pixel), 0);
    const float depth = isSky(stored) ? 1e7 : viewDepth(stored);
    return viewRay(pixel) * depth;
}

// the difference towards the neighbour nearer in depth, which stays on the same surface at edges
float3 tangent(float2 pixel, float3 centre, float2 axis)
{
    const float3 ahead = viewPosition(pixel + axis) - centre;
    const float3 behind = centre - viewPosition(pixel - axis);
    return abs(ahead.z) < abs(behind.z) ? ahead : behind;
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
    float3 normal = normalize(cross(tangent(pixel, centre, float2(0, 1)), tangent(pixel, centre, float2(1, 0))));
    if (dot(normal, centre) > 0)
        normal = -normal;
    Guides[id.xy] = float4(normalize(worldDirection(normal)), centre.z);
}
