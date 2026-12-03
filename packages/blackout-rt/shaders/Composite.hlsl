// Darkens the game's picture by the filtered occlusion, upsampled along the surfaces of each sample.
#include "Effect.hlsli"

Texture2D<float4> Guides : register(t3);
Texture2D<float2> Signal : register(t5);

static const float s_FadeStart = 60, s_FadeEnd = 120; // view depths over which the effect leaves the haze alone
static const float s_FullSupport = 0.05;              // the weight of matching texels from which they are fully believed

[RootSignature(EFFECT_ROOT)]
float4 vertex(uint id : SV_VertexID) : SV_Position
{
    return float4(((id << 1) & 2) * 2.0 - 1, 1 - (id & 2) * 2.0, 0, 1);
}

float openness(float2 pixel, float depth)
{
    const float2 texel = (pixel - Viewport.xy - 0.5) / Size.z;
    const int2 corner = int2(floor(texel));
    const float2 part = texel - corner;
    float value = 0, total = 0;
    for (int i = 0; i < 4; ++i)
    {
        const int2 q = clamp(corner + int2(i & 1, i >> 1), 0, int2(Size.xy) - 1);
        const float other = Guides.Load(int3(q, 0)).w;
        if (other <= 0)
            continue;
        const float bilinear = ((i & 1) ? part.x : 1 - part.x) * ((i >> 1) ? part.y : 1 - part.y);
        const float weight = (bilinear + 0.001) * exp(-abs(other - depth) / (0.01 + depth * 0.02));
        value += weight * Signal.Load(int3(q, 0)).x;
        total += weight;
    }
    // A sample on a surface that hardly any texel stands for fades to open, rather than taking the whole
    // occlusion of whatever matches it best or flipping to open where nothing does.
    return total > 1e-6 ? lerp(1, value / total, saturate(total / s_FullSupport)) : 1;
}

float shade(float2 pixel, uint index)
{
    const float stored = storedDepth(int2(pixel), index);
    if (isSky(stored))
        discard;
    const float depth = viewDepth(stored);
    const float strength = Settings.y * (1 - smoothstep(s_FadeStart, s_FadeEnd, depth));
    return saturate(1 - (1 - openness(pixel, depth)) * strength);
}

// multiplied into the picture, or shown alone
[RootSignature(EFFECT_ROOT)]
float4 pixel(float4 position : SV_Position, uint index : SV_SampleIndex) : SV_Target
{
    return float4(shade(position.xy, index).xxx, 1);
}
