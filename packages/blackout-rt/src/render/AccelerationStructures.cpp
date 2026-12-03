#include "AccelerationStructures.hpp"
#include <cstring>

namespace rt
{
    namespace
    {
        constexpr auto s_ShaderRead = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

        // the structure and the scratch buffer its build needs, the build recorded
        ComPtr<ID3D12Resource> buildStructure(const blackout::SceneFrame& frame, ID3D12Device5* device, ID3D12GraphicsCommandList4* commands, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs)
        {
            D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO size{};
            device->GetRaytracingAccelerationStructurePrebuildInfo(&inputs, &size);
            if (!size.ResultDataMaxSizeInBytes)
                return nullptr;
            auto result = createBuffer(device, size.ResultDataMaxSizeInBytes, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
            auto scratch = createBuffer(device, size.ScratchDataSizeInBytes, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
            if (!result || !scratch)
                return nullptr;
            transition(commands, scratch.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
            D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC description{};
            description.Inputs = inputs;
            description.DestAccelerationStructureData = result->GetGPUVirtualAddress();
            description.ScratchAccelerationStructureData = scratch->GetGPUVirtualAddress();
            commands->BuildRaytracingAccelerationStructure(&description, 0, nullptr);
            finishWrites(commands, result.Get());
            frame.retain(scratch.Get());
            frame.retain(result.Get());
            return result;
        }

        ComPtr<ID3D12Resource> uploadBuffer(const blackout::SceneFrame& frame, ID3D12Device* device, ID3D12GraphicsCommandList* commands, const void* data, std::size_t bytes)
        {
            auto staging = createBuffer(device, bytes, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
            auto buffer = createBuffer(device, bytes, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COMMON);
            void* mapped{};
            const D3D12_RANGE none{};
            if (!staging || !buffer || FAILED(staging->Map(0, &none, &mapped)))
                return nullptr;
            std::memcpy(mapped, data, bytes);
            staging->Unmap(0, nullptr);
            // the copy promotes the new buffer out of the common state
            commands->CopyBufferRegion(buffer.Get(), 0, staging.Get(), 0, bytes);
            transition(commands, buffer.Get(), D3D12_RESOURCE_STATE_COPY_DEST, s_ShaderRead);
            frame.retain(staging.Get());
            frame.retain(buffer.Get());
            return buffer;
        }
    }

    bool AccelerationStructures::build(const blackout::SceneFrame& frame, ID3D12Device5* device, ID3D12GraphicsCommandList4* commands, Unit& unit)
    {
        const auto& mesh = *unit.Mesh;
        unit.Positions = uploadBuffer(frame, device, commands, mesh.Positions.data(), mesh.Positions.size() * sizeof(float));
        unit.Indices = uploadBuffer(frame, device, commands, mesh.Indices.data(), mesh.Indices.size() * sizeof(std::uint32_t));
        if (!unit.Positions || !unit.Indices)
            return false;
        D3D12_RAYTRACING_GEOMETRY_DESC geometry{};
        geometry.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
        geometry.Flags = D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE;
        geometry.Triangles.VertexBuffer = { unit.Positions->GetGPUVirtualAddress(), 3 * sizeof(float) };
        geometry.Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
        geometry.Triangles.VertexCount = static_cast<UINT>(mesh.Positions.size() / 3);
        geometry.Triangles.IndexBuffer = unit.Indices->GetGPUVirtualAddress();
        geometry.Triangles.IndexFormat = DXGI_FORMAT_R32_UINT;
        geometry.Triangles.IndexCount = static_cast<UINT>(mesh.Indices.size());
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs{};
        inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
        inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
        inputs.NumDescs = 1;
        inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
        inputs.pGeometryDescs = &geometry;
        unit.Structure = buildStructure(frame, device, commands, inputs);
        return unit.Structure != nullptr;
    }

    bool AccelerationStructures::buildTop(const blackout::SceneFrame& frame, ID3D12Device5* device, ID3D12GraphicsCommandList4* commands)
    {
        D3D12_RAYTRACING_INSTANCE_DESC instances[retail::UnitSlot::Count]{};
        UINT count = 0;
        for (std::size_t i = 0; i < m_Units.size(); ++i)
        {
            if (!m_Units[i].Structure)
                continue;
            auto& instance = instances[count++];
            instance.Transform[0][0] = instance.Transform[1][1] = instance.Transform[2][2] = 1;
            instance.InstanceID = static_cast<UINT>(i);
            instance.InstanceMask = 0xFF;
            instance.Flags = D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_CULL_DISABLE;
            instance.AccelerationStructure = m_Units[i].Structure->GetGPUVirtualAddress();
        }
        m_Top.Reset();
        if (!count)
            return false;
        blackout::FrameUpload upload{};
        if (!frame.allocate(count * sizeof(instances[0]), D3D12_RAYTRACING_INSTANCE_DESCS_BYTE_ALIGNMENT, upload))
            return false;
        std::memcpy(upload.Data, instances, count * sizeof(instances[0]));
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs{};
        inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
        inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
        inputs.NumDescs = count;
        inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
        inputs.InstanceDescs = upload.GPUAddress;
        m_Top = buildStructure(frame, device, commands, inputs);
        return m_Top != nullptr;
    }

    bool AccelerationStructures::update(const blackout::SceneFrame& frame, ID3D12Device5* device, ID3D12GraphicsCommandList4* commands, const UnitMeshes& meshes)
    {
        bool changed = false;
        for (std::size_t i = 0; i < m_Units.size(); ++i)
        {
            auto& unit = m_Units[i];
            if (unit.Mesh == meshes[i])
                continue;
            // earlier frames still trace what is replaced
            for (auto* old : { unit.Positions.Get(), unit.Indices.Get(), unit.Structure.Get() })
                if (old)
                    frame.retain(old);
            unit = { meshes[i] };
            if (unit.Mesh && !build(frame, device, commands, unit))
                unit.Structure.Reset();
            changed = true;
        }
        if (!changed)
            return m_Top != nullptr;
        if (m_Top)
            frame.retain(m_Top.Get());
        return buildTop(frame, device, commands);
    }
}
