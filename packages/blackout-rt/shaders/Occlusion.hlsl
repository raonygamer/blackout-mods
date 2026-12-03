// One noisy estimate of how much of the hemisphere above each surface point the level leaves open.
#include "Effect.hlsli"

RaytracingAccelerationStructure Scene : register(t0);
Texture2D<float4> Guides : register(t3);
RWTexture2D<float2> Signal : register(u0);

uint hash(uint value)
{
    value = value * 747796405u + 2891336453u;
    value = ((value >> ((value >> 28u) + 4u)) ^ value) * 277803737u;
    return (value >> 22u) ^ value;
}

// a low discrepancy sequence over time and rays, shifted differently for every texel
float2 randomPair(uint2 texel, uint index)
{
    const uint seed = hash(texel.x + hash(texel.y));
    const float2 shift = float2(seed & 0xFFFF, seed >> 16) / 65536.0;
    return frac(shift + index * float2(0.7548776662, 0.5698402909));
}

float3 cosineDirection(float3 normal, float2 random)
{
    // a point on a sphere around the normal's tip is cosine distributed about the normal
    const float height = 1 - 2 * random.x;
    const float radius = sqrt(saturate(1 - height * height));
    const float angle = 6.283185307 * random.y;
    return normalize(normal + float3(radius * cos(angle), radius * sin(angle), height) * 0.999);
}

[RootSignature(EFFECT_ROOT)]
[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if (!inside(id.xy))
        return;
    const float4 guide = Guides.Load(int3(id.xy, 0));
    const float trust = length(guide.xyz);
    // rays from a surface of unknown direction would start into whatever lies behind it
    if (guide.w <= 0 || trust <= s_LeastTrust * 1.5)
    {
        Signal[id.xy] = float2(1, 0);
        return;
    }
    const float2 pixel = texelPixel(id.xy);
    const float depth = viewDepth(storedDepth(int2(pixel), 0)); // the guide's is rounded
    const float3 normal = normalize(guide.xyz);
    RayDesc ray;
    ray.Origin = worldPosition(pixel, depth) + normal * (0.01 + depth * 0.002);
    ray.TMin = 0;
    ray.TMax = Settings.x;
    const uint rays = uint(Settings.z);
    float open = 0;
    for (uint i = 0; i < rays; ++i)
    {
        ray.Direction = cosineDirection(normal, randomPair(id.xy, (Sequence.x % 1024) * rays + i));
        RayQuery<RAY_FLAG_FORCE_OPAQUE | RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH> query;
        query.TraceRayInline(Scene, RAY_FLAG_NONE, 0xFF, ray);
        while (query.Proceed())
        {
        }
        open += query.CommittedStatus() == COMMITTED_NOTHING;
    }
    Signal[id.xy] = float2(lerp(1, open / rays, saturate(trust)), 0);
}
