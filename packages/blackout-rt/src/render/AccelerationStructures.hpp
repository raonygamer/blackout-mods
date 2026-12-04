#pragma once
#include "Resources.hpp"
#include "scene/LevelScene.hpp"
#include <array>
#include <blackout/PreviewPass.hpp>
#include <blackout/ScenePass.hpp>

namespace rt
{
    // One bottom level structure per loaded unit and a top level over them, rebuilt only when a unit changes. A preview
    // has one structure over the geometry it lends instead, rebuilt when that changes.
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
        // built from the preview's buffer where it lies, without a copy
        bool update(const blackout::SceneFrame& frame, ID3D12Device5* device, ID3D12GraphicsCommandList4* commands, const blackout::PreviewGeometry& geometry);

        // instance IDs are slot numbers, 0 for a preview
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
        // keeps what earlier frames may still trace alive through this one
        void retire(const blackout::SceneFrame& frame);

        std::array<Unit, retail::UnitSlot::Count> m_Units;
        ComPtr<ID3D12Resource> m_Top;
        ComPtr<ID3D12Resource> m_Lent;   // the structure over a preview's geometry
        std::uint64_t m_LentRevision{}; // of that geometry
    };
}
