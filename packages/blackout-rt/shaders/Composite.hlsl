// Darkens the game's picture by the filtered occlusion, upsampled along the surfaces of each sample.
#include "Surface.hlsli"

Texture2D<float4> Guides : register(t3);
Texture2D<float2> Signal : register(t5);

static const float s_FadeStart = 60, s_FadeEnd = 120; // view depths over which the effect leaves the haze alone
static const float s_FullSupport = 0.05;              // the weight of matching texels from which they are fully believed

[RootSignature(EFFECT_ROOT)]
float4 vertex(uint id : SV_VertexID) : SV_Position
{
    return float4(((id << 1) & 2) * 2.0 - 1, 1 - (id & 2) * 2.0, 0, 1);
}

// The surface a sample of the picture lies on, known where texels cover more than a pixel.
struct Surface
{
    float3 Position, Normal; // world space
    float Depth, Trust;      // view depth, and how far the normal can be believed
};

// How well a signal texel stands for a surface. A texel of its own pixel matches by depth. One standing for
// several matches on the surface's plane and facing its way, and says little if no direction was found for
// it: it was not traced.
float likeness(Surface surface, int2 q, float4 other)
{
    if (Size.z == 1)
        return exp(-abs(other.w - surface.Depth) / (0.01 + surface.Depth * 0.02));
    const float3 normal = normalize(other.xyz);
    const float plane = abs(dot(surface.Position - worldPosition(texelPixel(q), other.w), normal));
    const float facing = pow(saturate(dot(surface.Normal, normal)), 8);
    return saturate(length(other.xyz)) * facing * exp(-plane / (0.01 + surface.Depth * 0.004));
}

// Joint bilateral upsampling. The texels around a sample are tried first, and a wider ring where those lie
// on other surfaces: one narrower than a texel is only met by some of the texels along it.
float openness(Surface surface, float2 pixel)
{
    const float2 texel = (pixel - Viewport.xy - 0.5) / Size.z;
    const int2 corner = int2(floor(texel));
    float value = 0, total = 0;
    for (int ring = 0; ring <= 1 && total < s_FullSupport; ++ring)
        for (int y = -ring; y <= 1 + ring; ++y)
            for (int x = -ring; x <= 1 + ring; ++x)
            {
                // the ring only adds to what the inner texels have given
                if (ring && x >= 0 && x <= 1 && y >= 0 && y <= 1)
                    continue;
                const int2 q = corner + int2(x, y);
                if (!inside(q))
                    continue;
                const float4 other = Guides.Load(int3(q, 0));
                if (other.w <= 0)
                    continue;
                const float2 near = saturate(1 - abs(texel - q) / (1.0 + ring));
                const float weight = (near.x * near.y + 0.001) * likeness(surface, q, other);
                value += weight * Signal.Load(int3(q, 0)).x;
                total += weight;
            }
    // A sample on a surface that hardly any texel stands for fades to open, rather than taking the whole
    // occlusion of whatever matches it best or flipping to open where nothing does.
    return total > 1e-6 ? lerp(1, value / total, saturate(total / s_FullSupport)) : 1;
}

// Most samples lie within one flat surface, which the four texels around them show without looking at the
// sample's own: true with their blend where they face one way and the sample is on each of their planes.
bool flatAround(float3 position, float2 pixel, out float value)
{
    const float2 texel = (pixel - Viewport.xy - 0.5) / Size.z;
    const int2 corner = int2(floor(texel));
    const float2 part = texel - corner;
    float3 first = 0;
    value = 0;
    for (int i = 0; i < 4; ++i)
    {
        const int2 q = corner + int2(i & 1, i >> 1);
        if (!inside(q))
            return false;
        const float4 other = Guides.Load(int3(q, 0));
        if (other.w <= 0 || length(other.xyz) < 0.99)
            return false;
        const float3 normal = normalize(other.xyz);
        if (i == 0)
            first = normal;
        if (dot(first, normal) < 0.99 || abs(dot(position - worldPosition(texelPixel(q), other.w), normal)) > 0.005 + other.w * 0.001)
            return false;
        value += ((i & 1) ? part.x : 1 - part.x) * ((i >> 1) ? part.y : 1 - part.y) * Signal.Load(int3(q, 0)).x;
    }
    return true;
}

float upsampled(float2 pixel, uint index, float depth)
{
    Surface surface = (Surface)0;
    surface.Depth = depth;
    if (Size.z == 1)
        return openness(surface, pixel);
    surface.Position = worldPosition(pixel, depth);
    float blend;
    if (flatAround(surface.Position, pixel, blend))
        return blend;
    surface.Normal = normalize(worldDirection(surfaceNormal(pixel, index, viewRay(pixel) * depth, surface.Trust)));
    // as where each pixel is traced, a surface of unknown direction stays open
    return surface.Trust > 0 ? lerp(1, openness(surface, pixel), surface.Trust) : 1;
}

float shade(float2 pixel, uint index)
{
    const float stored = storedDepth(int2(pixel), index);
    if (isSky(stored))
        discard;
    const float depth = viewDepth(stored);
    const float strength = Settings.y * (1 - smoothstep(s_FadeStart, s_FadeEnd, depth));
    return strength > 0 ? saturate(1 - (1 - upsampled(pixel, index, depth)) * strength) : 1;
}

// multiplied into the picture, or shown alone
[RootSignature(EFFECT_ROOT)]
float4 pixel(float4 position : SV_Position, uint index : SV_SampleIndex) : SV_Target
{
    return float4(shade(position.xy, index).xxx, 1);
}
