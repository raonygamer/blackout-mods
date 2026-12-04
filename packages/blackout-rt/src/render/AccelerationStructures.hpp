#pragma once
#include "Resources.hpp"
#include "scene/LevelScene.hpp"
#include <array>
#include <blackout/ScenePass.hpp>

namespace rt
{
    // One bottom level structure per loaded unit and a top level over them, rebuilt only when a unit changes.
    class AccelerationStructures
    {
    public:
        struct Unit
        {
            std::shared_ptr<const UnitMesh> Mesh;
            ComPtr<ID3D12Resource> Positions, Indices, Structure;
        };

        // Records what the change from the structures held to these meshes needs. False when nothing can be traced.
        bool update(const blackout::SceneFrame& frame, ID3D12Device5* device, ID3D12GraphicsCommandList4* commands, const UnitMeshes& meshes);

        // instance IDs are slot numbers
        D3D12_GPU_VIRTUAL_ADDRESS scene() const
        {
            return m_Top ? m_Top->GetGPUVirtualAddress() : 0;
        }

        const std::array<Unit, retail::UnitSlot::Count>& units() const
        {
            return m_Units;
        }

    private:
        bool build(const blackout::SceneFrame& frame, ID3D12Device5* device, ID3D12GraphicsCommandList4* commands, Unit& unit);
        bool buildTop(const blackout::SceneFrame& frame, ID3D12Device5* device, ID3D12GraphicsCommandList4* commands);

        std::array<Unit, retail::UnitSlot::Count> m_Units;
        ComPtr<ID3D12Resource> m_Top;
    };
}
