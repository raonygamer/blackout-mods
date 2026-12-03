#pragma once
#include "AccelerationStructures.hpp"
#include "ViewConstants.hpp"
#include <map>

namespace rt
{
    class DebugView
    {
    public:
        enum class Mode : std::uint32_t
        {
            Off,
            Geometry,
            Alignment,
            Occlusion, // the ambient occlusion alone, drawn by that effect
            Count
        };

        // draws over the frame's colour, leaving both images in their states
        void record(const blackout::SceneFrame& frame, const AccelerationStructures& scene, ViewConstants view, Mode mode);

    private:
        static constexpr UINT s_Descriptors = 6, s_Sets = 8;

        bool prepare(ID3D12Device* device);
        ID3D12PipelineState* pipeline(ID3D12Device* device, DXGI_FORMAT format, UINT samples);
        D3D12_GPU_DESCRIPTOR_HANDLE describe(const blackout::SceneFrame& frame, const AccelerationStructures& scene);

        ComPtr<ID3D12RootSignature> m_Root;
        ComPtr<ID3D12DescriptorHeap> m_Heap;
        std::map<std::pair<DXGI_FORMAT, UINT>, ComPtr<ID3D12PipelineState>> m_Pipelines;
        UINT m_Increment{}, m_Set{};
    };
}
