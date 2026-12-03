#include "EffectPasses.hpp"
#include <cstring>

namespace rt
{
    namespace
    {
        constexpr auto s_DepthRead = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

        D3D12_GPU_VIRTUAL_ADDRESS upload(const blackout::SceneFrame& frame, const void* data, std::size_t bytes)
        {
            blackout::FrameUpload out{};
            if (!frame.allocate(bytes, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT, out))
                return 0;
            std::memcpy(out.Data, data, bytes);
            return out.GPUAddress;
        }
    }

    bool EffectPasses::prepare(ID3D12Device* device, std::span<const unsigned char> shader)
    {
        if (m_Root)
            return true;
        const D3D12_DESCRIPTOR_HEAP_DESC heap{ D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, s_Descriptors * s_Passes * s_Frames, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
        if (FAILED(device->CreateDescriptorHeap(&heap, IID_PPV_ARGS(&m_Heap))) || FAILED(device->CreateRootSignature(0, shader.data(), shader.size(), IID_PPV_ARGS(&m_Root))))
            return false;
        m_Increment = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        return true;
    }

    ComPtr<ID3D12PipelineState> EffectPasses::compute(ID3D12Device* device, std::span<const unsigned char> shader) const
    {
        D3D12_COMPUTE_PIPELINE_STATE_DESC description{};
        description.pRootSignature = m_Root.Get();
        description.CS = { shader.data(), shader.size() };
        ComPtr<ID3D12PipelineState> pipeline;
        if (FAILED(device->CreateComputePipelineState(&description, IID_PPV_ARGS(&pipeline))))
            return nullptr;
        return pipeline;
    }

    bool EffectPasses::begin(const blackout::SceneFrame& frame, const ViewConstants& view, const EffectConstants& effect, D3D12_GPU_VIRTUAL_ADDRESS scene)
    {
        m_View = upload(frame, &view, sizeof(view));
        m_Effect = upload(frame, &effect, sizeof(effect));
        if (!m_View || !m_Effect)
            return false;
        m_Frame = &frame;
        m_Scene = scene;
        m_Slot = (m_Slot + 1) % s_Frames;
        m_Pass = 0;
        auto* commands = frame.Commands;
        transition(commands, frame.Depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, s_DepthRead);
        // the depth cannot stay bound while it is read
        commands->OMSetRenderTargets(0, nullptr, FALSE, nullptr);
        ID3D12DescriptorHeap* heaps[]{ m_Heap.Get() };
        commands->SetDescriptorHeaps(1, heaps);
        commands->SetComputeRootSignature(m_Root.Get());
        commands->SetComputeRootConstantBufferView(0, m_View);
        commands->SetComputeRootConstantBufferView(1, m_Effect);
        commands->SetComputeRootShaderResourceView(3, m_Scene);
        frame.retain(m_Heap.Get());
        frame.retain(m_Root.Get());
        return true;
    }

    // the depth in the dimension it has, a null view in the other, then the bound textures or null views
    D3D12_GPU_DESCRIPTOR_HANDLE EffectPasses::describe(const Bindings& bindings)
    {
        const UINT first = (m_Slot * s_Passes + m_Pass++ % s_Passes) * s_Descriptors;
        auto cpu = m_Heap->GetCPUDescriptorHandleForHeapStart();
        cpu.ptr += SIZE_T(first) * m_Increment;
        auto gpu = m_Heap->GetGPUDescriptorHandleForHeapStart();
        gpu.ptr += UINT64(first) * m_Increment;
        for (const bool multisampled : { false, true })
        {
            D3D12_SHADER_RESOURCE_VIEW_DESC view{};
            view.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
            view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            view.ViewDimension = multisampled ? D3D12_SRV_DIMENSION_TEXTURE2DMS : D3D12_SRV_DIMENSION_TEXTURE2D;
            if (!multisampled)
                view.Texture2D.MipLevels = 1;
            m_Frame->Device->CreateShaderResourceView(multisampled == (m_Frame->Samples > 1) ? m_Frame->Depth : nullptr, &view, cpu);
            cpu.ptr += m_Increment;
        }
        for (auto* texture : { bindings.Guides, bindings.PreviousGuides, bindings.Signal, bindings.History, bindings.Moments })
        {
            D3D12_SHADER_RESOURCE_VIEW_DESC view{};
            view.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
            view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
            view.Texture2D.MipLevels = 1;
            if (texture)
                texture->read(m_Frame->Commands);
            m_Frame->Device->CreateShaderResourceView(texture ? texture->resource() : nullptr, texture ? nullptr : &view, cpu);
            cpu.ptr += m_Increment;
        }
        for (auto* texture : { bindings.Output, bindings.SecondOutput })
        {
            D3D12_UNORDERED_ACCESS_VIEW_DESC view{};
            view.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
            view.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
            if (texture)
                texture->write(m_Frame->Commands);
            m_Frame->Device->CreateUnorderedAccessView(texture ? texture->resource() : nullptr, nullptr, texture ? nullptr : &view, cpu);
            cpu.ptr += m_Increment;
        }
        return gpu;
    }

    void EffectPasses::dispatch(ID3D12PipelineState* pipeline, const Bindings& bindings, std::uint32_t width, std::uint32_t height, std::uint32_t step)
    {
        auto* commands = m_Frame->Commands;
        const auto table = describe(bindings);
        commands->SetPipelineState(pipeline);
        commands->SetComputeRoot32BitConstant(2, step, 0);
        commands->SetComputeRootDescriptorTable(4, table);
        commands->Dispatch((width + 7) / 8, (height + 7) / 8, 1);
        m_Frame->retain(pipeline);
    }

    void EffectPasses::draw(ID3D12PipelineState* pipeline, const Bindings& bindings)
    {
        auto* commands = m_Frame->Commands;
        const auto table = describe(bindings);
        const D3D12_CPU_DESCRIPTOR_HANDLE target{ static_cast<SIZE_T>(m_Frame->ColourView) };
        commands->OMSetRenderTargets(1, &target, FALSE, nullptr);
        const D3D12_VIEWPORT viewport{ m_Frame->ViewLeft, m_Frame->ViewTop, m_Frame->ViewWidth, m_Frame->ViewHeight, 0, 1 };
        const D3D12_RECT scissor{ LONG(m_Frame->ViewLeft), LONG(m_Frame->ViewTop), LONG(m_Frame->ViewLeft + m_Frame->ViewWidth), LONG(m_Frame->ViewTop + m_Frame->ViewHeight) };
        commands->RSSetViewports(1, &viewport);
        commands->RSSetScissorRects(1, &scissor);
        commands->SetGraphicsRootSignature(m_Root.Get());
        commands->SetGraphicsRootConstantBufferView(0, m_View);
        commands->SetGraphicsRootConstantBufferView(1, m_Effect);
        commands->SetGraphicsRoot32BitConstant(2, 0, 0);
        commands->SetGraphicsRootShaderResourceView(3, m_Scene);
        commands->SetGraphicsRootDescriptorTable(4, table);
        commands->SetPipelineState(pipeline);
        commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        commands->DrawInstanced(3, 1, 0, 0);
        m_Frame->retain(pipeline);
    }

    void EffectPasses::end()
    {
        transition(m_Frame->Commands, m_Frame->Depth, s_DepthRead, D3D12_RESOURCE_STATE_DEPTH_WRITE);
        m_Frame = nullptr;
    }
}
