#include "DebugView.hpp"
#include "DebugViewPixel.h"
#include "DebugViewPixelMultisampled.h"
#include "DebugViewVertex.h"
#include <cstring>

namespace rt
{
    bool DebugView::prepare(ID3D12Device* device)
    {
        if (m_Root)
            return true;
        const D3D12_DESCRIPTOR_RANGE range{ D3D12_DESCRIPTOR_RANGE_TYPE_SRV, s_Descriptors, 1, 0, 0 };
        D3D12_ROOT_PARAMETER parameters[3]{};
        parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
        parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
        parameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        parameters[2].DescriptorTable = { 1, &range };
        const D3D12_ROOT_SIGNATURE_DESC description{ 3, parameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_NONE };
        ComPtr<ID3DBlob> blob, error;
        const D3D12_DESCRIPTOR_HEAP_DESC heap{ D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, s_Descriptors * s_Sets, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
        if (FAILED(D3D12SerializeRootSignature(&description, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &error)) ||
            FAILED(device->CreateDescriptorHeap(&heap, IID_PPV_ARGS(&m_Heap))) ||
            FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&m_Root))))
            return false;
        m_Increment = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        return true;
    }

    ID3D12PipelineState* DebugView::pipeline(ID3D12Device* device, DXGI_FORMAT format, UINT samples)
    {
        auto [entry, added] = m_Pipelines.try_emplace({ format, samples });
        if (!added)
            return entry->second.Get();
        D3D12_GRAPHICS_PIPELINE_STATE_DESC description{};
        description.pRootSignature = m_Root.Get();
        description.VS = { DebugViewVertex, sizeof(DebugViewVertex) };
        description.PS = samples > 1 ? D3D12_SHADER_BYTECODE{ DebugViewPixelMultisampled, sizeof(DebugViewPixelMultisampled) }
                                     : D3D12_SHADER_BYTECODE{ DebugViewPixel, sizeof(DebugViewPixel) };
        auto& blend = description.BlendState.RenderTarget[0];
        blend = { TRUE, FALSE, D3D12_BLEND_SRC_ALPHA, D3D12_BLEND_INV_SRC_ALPHA, D3D12_BLEND_OP_ADD, D3D12_BLEND_ZERO, D3D12_BLEND_ONE, D3D12_BLEND_OP_ADD,
                  D3D12_LOGIC_OP_NOOP, D3D12_COLOR_WRITE_ENABLE_RED | D3D12_COLOR_WRITE_ENABLE_GREEN | D3D12_COLOR_WRITE_ENABLE_BLUE };
        description.SampleMask = UINT_MAX;
        description.RasterizerState = { D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE };
        description.RasterizerState.DepthClipEnable = TRUE;
        description.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        description.NumRenderTargets = 1;
        description.RTVFormats[0] = format;
        description.SampleDesc.Count = samples;
        device->CreateGraphicsPipelineState(&description, IID_PPV_ARGS(&entry->second));
        return entry->second.Get();
    }

    // depth, then each slot's positions and indices; empty slots get null views
    D3D12_GPU_DESCRIPTOR_HANDLE DebugView::describe(const blackout::SceneFrame& frame, const AccelerationStructures& scene)
    {
        m_Set = (m_Set + 1) % s_Sets;
        auto cpu = m_Heap->GetCPUDescriptorHandleForHeapStart();
        cpu.ptr += SIZE_T(m_Set * s_Descriptors) * m_Increment;
        auto gpu = m_Heap->GetGPUDescriptorHandleForHeapStart();
        gpu.ptr += UINT64(m_Set * s_Descriptors) * m_Increment;
        const auto next = [&](ID3D12Resource* resource, const D3D12_SHADER_RESOURCE_VIEW_DESC& view)
        {
            frame.Device->CreateShaderResourceView(resource, &view, cpu);
            cpu.ptr += m_Increment;
        };
        for (const bool multisampled : { false, true })
        {
            D3D12_SHADER_RESOURCE_VIEW_DESC view{};
            view.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
            view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            view.ViewDimension = multisampled ? D3D12_SRV_DIMENSION_TEXTURE2DMS : D3D12_SRV_DIMENSION_TEXTURE2D;
            if (!multisampled)
                view.Texture2D.MipLevels = 1;
            next(multisampled == (frame.Samples > 1) ? frame.Depth : nullptr, view);
        }
        for (const bool indices : { false, true })
        {
            for (const auto& unit : scene.units())
            {
                D3D12_SHADER_RESOURCE_VIEW_DESC view{};
                view.Format = DXGI_FORMAT_UNKNOWN;
                view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
                view.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
                view.Buffer.StructureByteStride = indices ? sizeof(std::uint32_t) : 3 * sizeof(float);
                ID3D12Resource* buffer = indices ? unit.Indices.Get() : unit.Positions.Get();
                if (unit.Structure)
                    view.Buffer.NumElements = static_cast<UINT>(indices ? unit.Mesh->Indices.size() : unit.Mesh->Positions.size() / 3);
                next(unit.Structure ? buffer : nullptr, view);
            }
        }
        return gpu;
    }

    void DebugView::record(const blackout::SceneFrame& frame, const AccelerationStructures& scene, ViewConstants view, Mode mode)
    {
        if (!prepare(frame.Device))
            return;
        auto* state = pipeline(frame.Device, static_cast<DXGI_FORMAT>(frame.ColourFormat), frame.Samples);
        blackout::FrameUpload upload{};
        if (!state || !frame.allocate(sizeof(view), D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT, upload))
            return;
        view.Options[0] = static_cast<std::uint32_t>(mode);
        std::memcpy(upload.Data, &view, sizeof(view));
        auto* commands = frame.Commands;
        transition(commands, frame.Depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        const D3D12_CPU_DESCRIPTOR_HANDLE target{ static_cast<SIZE_T>(frame.ColourView) };
        commands->OMSetRenderTargets(1, &target, FALSE, nullptr);
        const D3D12_VIEWPORT viewport{ frame.ViewLeft, frame.ViewTop, frame.ViewWidth, frame.ViewHeight, 0, 1 };
        const D3D12_RECT scissor{ LONG(frame.ViewLeft), LONG(frame.ViewTop), LONG(frame.ViewLeft + frame.ViewWidth), LONG(frame.ViewTop + frame.ViewHeight) };
        commands->RSSetViewports(1, &viewport);
        commands->RSSetScissorRects(1, &scissor);
        ID3D12DescriptorHeap* heaps[]{ m_Heap.Get() };
        commands->SetDescriptorHeaps(1, heaps);
        commands->SetGraphicsRootSignature(m_Root.Get());
        commands->SetGraphicsRootConstantBufferView(0, upload.GPUAddress);
        commands->SetGraphicsRootShaderResourceView(1, scene.scene());
        commands->SetGraphicsRootDescriptorTable(2, describe(frame, scene));
        commands->SetPipelineState(state);
        commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        commands->DrawInstanced(3, 1, 0, 0);
        transition(commands, frame.Depth, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
        frame.retain(m_Heap.Get());
        frame.retain(m_Root.Get());
        frame.retain(state);
    }
}
