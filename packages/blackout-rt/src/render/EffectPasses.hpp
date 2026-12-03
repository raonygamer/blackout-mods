#pragma once
#include "EffectConstants.hpp"
#include "Texture.hpp"
#include "ViewConstants.hpp"
#include <array>
#include <span>

namespace rt
{
    // Records the passes declared with EFFECT_ROOT in shaders/Effect.hlsli: their root signature,
    // descriptors and the frame state they share. Textures are left readable or writable as bound.
    class EffectPasses
    {
    public:
        struct Bindings
        {
            Texture* Guides{};         // t3
            Texture* PreviousGuides{}; // t4
            Texture* Signal{};         // t5
            Texture* History{};        // t6
            Texture* Moments{};        // t7
            Texture* Output{};         // u0
            Texture* SecondOutput{};   // u1
        };

        // the shader carries the root signature every pass uses
        bool prepare(ID3D12Device* device, std::span<const unsigned char> shader);
        ComPtr<ID3D12PipelineState> compute(ID3D12Device* device, std::span<const unsigned char> shader) const;

        ID3D12RootSignature* root() const
        {
            return m_Root.Get();
        }

        // binds the frame's constants, depth and scene, leaving the depth readable until end
        bool begin(const blackout::SceneFrame& frame, const ViewConstants& view, const EffectConstants& effect, D3D12_GPU_VIRTUAL_ADDRESS scene);
        void dispatch(ID3D12PipelineState* pipeline, const Bindings& bindings, std::uint32_t width, std::uint32_t height, std::uint32_t step = 0);
        // a triangle over the camera's area of the frame's colour
        void draw(ID3D12PipelineState* pipeline, const Bindings& bindings);
        void end();

    private:
        static constexpr UINT s_Descriptors = 9, s_Passes = 16, s_Frames = 8;

        D3D12_GPU_DESCRIPTOR_HANDLE describe(const Bindings& bindings);

        ComPtr<ID3D12RootSignature> m_Root;
        ComPtr<ID3D12DescriptorHeap> m_Heap;
        const blackout::SceneFrame* m_Frame{};
        D3D12_GPU_VIRTUAL_ADDRESS m_View{}, m_Effect{}, m_Scene{};
        UINT m_Increment{}, m_Slot{}, m_Pass{};
    };
}
