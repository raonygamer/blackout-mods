#include "Renderer.hpp"

namespace rt
{
    // inline ray queries: DirectX Raytracing 1.1 with shader model 6.5
    bool Renderer::detect(ID3D12Device* device)
    {
        if (m_Support != Support::Unknown)
            return m_Support == Support::Available;
        D3D12_FEATURE_DATA_D3D12_OPTIONS5 options{};
        D3D12_FEATURE_DATA_SHADER_MODEL model{ D3D_SHADER_MODEL_6_5 };
        const bool available = SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options, sizeof(options))) &&
                               options.RaytracingTier >= D3D12_RAYTRACING_TIER_1_1 &&
                               SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &model, sizeof(model))) &&
                               model.HighestShaderModel >= D3D_SHADER_MODEL_6_5 && SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&m_Device)));
        m_Support = available ? Support::Available : Support::Unavailable;
        return available;
    }

    void Renderer::record(const blackout::SceneFrame& frame, const UnitMeshes& meshes, const RenderOptions& options)
    {
        ComPtr<ID3D12GraphicsCommandList4> commands;
        if (!detect(frame.Device) || FAILED(frame.Commands->QueryInterface(IID_PPV_ARGS(&commands))))
            return;
        // turned off, the units' structures are let go
        if (!m_Scene.update(frame, m_Device.Get(), commands.Get(), options.Enabled ? meshes : UnitMeshes{}))
            m_Occlusion.release(frame);
        else
            trace(frame, options, true);
    }

    void Renderer::record(const blackout::PreviewFrame& frame, const RenderOptions& options)
    {
        ComPtr<ID3D12GraphicsCommandList4> commands;
        const auto& scene = frame.Scene;
        if (!detect(scene.Device) || FAILED(scene.Commands->QueryInterface(IID_PPV_ARGS(&commands))))
            return;
        // the debug views read the units' own buffers, which a preview does not have
        if (!options.Enabled || !m_Scene.update(scene, m_Device.Get(), commands.Get(), frame.Geometry))
            m_Occlusion.release(scene);
        else
            trace(scene, options, false);
    }

    void Renderer::trace(const blackout::SceneFrame& frame, const RenderOptions& options, bool debug)
    {
        using enum DebugView::Mode;
        const bool traced = debug && (options.Debug == Geometry || options.Debug == Alignment);
        const bool occlusion = options.Enabled && !traced && (options.Occlusion || options.Debug == Occlusion);
        if (!occlusion)
            m_Occlusion.release(frame);
        ViewConstants view;
        if (!ViewConstants::from(frame, view))
            return;
        if (traced)
            m_Debug.record(frame, m_Scene, view, options.Debug);
        else if (occlusion)
            m_Occlusion.record(frame, m_Scene, view, options);
    }
}
