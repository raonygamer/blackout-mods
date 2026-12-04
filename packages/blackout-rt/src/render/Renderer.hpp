#pragma once
#include "AccelerationStructures.hpp"
#include "DebugView.hpp"
#include "RenderOptions.hpp"
#include "effects/AmbientOcclusion.hpp"
#include <atomic>

namespace rt
{
    enum class Support
    {
        Unknown, // no frame has been seen
        Available,
        Unavailable
    };

    // Records a scene pass. Everything but support runs on the render thread.
    class Renderer
    {
    public:
        void record(const blackout::SceneFrame& frame, const UnitMeshes& meshes, const RenderOptions& options);
        // a view Runtime draws for its menus, with the geometry it lends; one renderer serves only these
        void record(const blackout::PreviewFrame& frame, const RenderOptions& options);

        Support support() const
        {
            return m_Support.load(std::memory_order_relaxed);
        }

    private:
        bool detect(ID3D12Device* device);
        // the effect chosen over a scene whose structures are up to date
        void trace(const blackout::SceneFrame& frame, const RenderOptions& options, bool debug);

        std::atomic<Support> m_Support{ Support::Unknown };
        ComPtr<ID3D12Device5> m_Device;
        AccelerationStructures m_Scene;
        DebugView m_Debug;
        AmbientOcclusion m_Occlusion;
    };
}
