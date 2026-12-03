#include "render/Renderer.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dxgi1_6.h>
#include <string>
#include <vector>

namespace
{
    using rt::ComPtr;
    constexpr UINT s_Width = 128, s_Height = 128;
    constexpr std::uint64_t s_UploadSize = 1 << 20;
    constexpr float s_Near = 0.08f, s_Far = 1000.f;

    void check(bool ok, const char* what)
    {
        if (ok)
            return;
        std::printf("FAILED: %s\n", what);
        std::exit(1);
    }

    void check(HRESULT result, const char* what)
    {
        if (FAILED(result))
            std::printf("HRESULT 0x%08lx\n", result);
        check(SUCCEEDED(result), what);
    }

    struct Pixel
    {
        int B, G, R, A;
    };

    // Stands in for the host renderer: one colour and depth pair, a command list and what a scene pass borrows.
    class Host
    {
    public:
        Host()
        {
            check(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&Device)), "device");
            const D3D12_COMMAND_QUEUE_DESC queue{ D3D12_COMMAND_LIST_TYPE_DIRECT };
            check(Device->CreateCommandQueue(&queue, IID_PPV_ARGS(&Queue)), "queue");
            check(Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&Allocator)), "allocator");
            check(Device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, Allocator.Get(), nullptr, IID_PPV_ARGS(&Commands)), "list");
            check(Commands->Close(), "close");
            check(Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&Fence)), "fence");
            Event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            Upload = rt::createBuffer(Device.Get(), s_UploadSize, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
            check(Upload && SUCCEEDED(Upload->Map(0, nullptr, reinterpret_cast<void**>(&Mapped))), "upload");
        }

        // draws one frame: the colour cleared grey, the depth to what a surface at drawnDepth would leave
        std::vector<Pixel> render(UINT samples, float drawnDepth, rt::Renderer& renderer, const rt::UnitMeshes& meshes, const rt::RenderOptions& options, const blackout::SceneCamera& camera)
        {
            const auto colour = texture(DXGI_FORMAT_B8G8R8A8_UNORM, samples, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET, D3D12_RESOURCE_STATE_RENDER_TARGET);
            const auto depth = texture(DXGI_FORMAT_R24G8_TYPELESS, samples, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL, D3D12_RESOURCE_STATE_DEPTH_WRITE);
            const auto resolved = texture(DXGI_FORMAT_B8G8R8A8_UNORM, 1, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_RESOLVE_DEST);
            ComPtr<ID3D12DescriptorHeap> targets, depths;
            const D3D12_DESCRIPTOR_HEAP_DESC rtv{ D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1 }, dsv{ D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1 };
            check(Device->CreateDescriptorHeap(&rtv, IID_PPV_ARGS(&targets)), "rtv heap");
            check(Device->CreateDescriptorHeap(&dsv, IID_PPV_ARGS(&depths)), "dsv heap");
            const auto view = targets->GetCPUDescriptorHandleForHeapStart();
            const auto depthView = depths->GetCPUDescriptorHandleForHeapStart();
            Device->CreateRenderTargetView(colour.Get(), nullptr, view);
            D3D12_DEPTH_STENCIL_VIEW_DESC description{ DXGI_FORMAT_D24_UNORM_S8_UINT, samples > 1 ? D3D12_DSV_DIMENSION_TEXTURE2DMS : D3D12_DSV_DIMENSION_TEXTURE2D };
            Device->CreateDepthStencilView(depth.Get(), &description, depthView);

            check(Allocator->Reset(), "reset allocator");
            check(Commands->Reset(Allocator.Get(), nullptr), "reset list");
            Used = 0;
            const float grey[4]{ 0.5f, 0.5f, 0.5f, 1 };
            Commands->ClearRenderTargetView(view, grey, 0, nullptr);
            const float stored = drawnDepth > 0 ? s_Far / (s_Far - s_Near) * (1 - s_Near / drawnDepth) : 1;
            Commands->ClearDepthStencilView(depthView, D3D12_CLEAR_FLAG_DEPTH, stored, 0, 0, nullptr);
            const blackout::SceneFrame frame{ Device.Get(), Commands.Get(), colour.Get(), depth.Get(), view.ptr, DXGI_FORMAT_B8G8R8A8_UNORM, s_Width, s_Height, samples,
                                              0, 0, float(s_Width), float(s_Height), 0, 1, ++Frame, camera, this, allocate, retain };
            renderer.record(frame, meshes, options);

            if (samples > 1)
            {
                rt::transition(Commands.Get(), colour.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_RESOLVE_SOURCE);
                Commands->ResolveSubresource(resolved.Get(), 0, colour.Get(), 0, DXGI_FORMAT_B8G8R8A8_UNORM);
            }
            auto* source = samples > 1 ? resolved.Get() : colour.Get();
            rt::transition(Commands.Get(), source, samples > 1 ? D3D12_RESOURCE_STATE_RESOLVE_DEST : D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
            constexpr UINT pitch = s_Width * 4;
            static_assert(pitch % D3D12_TEXTURE_DATA_PITCH_ALIGNMENT == 0);
            const auto readback = rt::createBuffer(Device.Get(), pitch * s_Height, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST);
            D3D12_TEXTURE_COPY_LOCATION to{ readback.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
            to.PlacedFootprint.Footprint = { DXGI_FORMAT_B8G8R8A8_UNORM, s_Width, s_Height, 1, pitch };
            const D3D12_TEXTURE_COPY_LOCATION from{ source, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
            Commands->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
            check(Commands->Close(), "close frame");
            ID3D12CommandList* lists[]{ Commands.Get() };
            Queue->ExecuteCommandLists(1, lists);
            check(Queue->Signal(Fence.Get(), ++Signalled), "signal");
            check(Fence->SetEventOnCompletion(Signalled, Event), "event");
            check(WaitForSingleObject(Event, 120000) == WAIT_OBJECT_0, "GPU finished");
            check(Device->GetDeviceRemovedReason(), "device kept");
            Retained.clear();
            std::uint8_t* bytes{};
            check(readback->Map(0, nullptr, reinterpret_cast<void**>(&bytes)), "map");
            std::vector<Pixel> pixels(s_Width * s_Height);
            for (std::size_t i = 0; i < pixels.size(); ++i)
                pixels[i] = { bytes[i * 4], bytes[i * 4 + 1], bytes[i * 4 + 2], bytes[i * 4 + 3] };
            return pixels;
        }

        ComPtr<ID3D12Device> Device;

    private:
        ComPtr<ID3D12Resource> texture(DXGI_FORMAT format, UINT samples, D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES state)
        {
            const D3D12_HEAP_PROPERTIES heap{ D3D12_HEAP_TYPE_DEFAULT };
            const D3D12_RESOURCE_DESC description{ D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, s_Width, s_Height, 1, 1, format, { samples, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, flags };
            ComPtr<ID3D12Resource> result;
            check(Device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &description, state, nullptr, IID_PPV_ARGS(&result)), "texture");
            return result;
        }

        static bool allocate(void* context, std::uint64_t bytes, std::uint32_t alignment, blackout::FrameUpload& out)
        {
            auto& host = *static_cast<Host*>(context);
            const auto offset = (host.Used + alignment - 1) & ~std::uint64_t(alignment - 1);
            if (offset + bytes > s_UploadSize)
                return false;
            host.Used = offset + bytes;
            out = { host.Upload.Get(), host.Mapped + offset, offset, host.Upload->GetGPUVirtualAddress() + offset };
            return true;
        }

        static void retain(void* context, IUnknown* object)
        {
            static_cast<Host*>(context)->Retained.emplace_back(object);
        }

        ComPtr<ID3D12CommandQueue> Queue;
        ComPtr<ID3D12CommandAllocator> Allocator;
        ComPtr<ID3D12GraphicsCommandList> Commands;
        ComPtr<ID3D12Fence> Fence;
        ComPtr<ID3D12Resource> Upload;
        std::vector<ComPtr<IUnknown>> Retained;
        std::uint8_t* Mapped{};
        std::uint64_t Used{}, Signalled{}, Frame{};
        HANDLE Event{};
    };

    std::shared_ptr<const rt::UnitMesh> quad(float left, float right, float bottom, float top, float z)
    {
        auto mesh = std::make_shared<rt::UnitMesh>();
        mesh->Positions = { left, bottom, z, right, bottom, z, right, top, z, left, top, z };
        mesh->Indices = { 0, 1, 2, 0, 2, 3 };
        return mesh;
    }

    // a camera at the position looking along +z, with a 90 degree view
    blackout::SceneCamera camera(float x, float y, float z)
    {
        blackout::SceneCamera out{};
        const float view[16]{ 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -x, -y, -z, 1 };
        const float projection[16]{ 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, s_Far / (s_Far - s_Near), 1, 0, 0, -s_Near * s_Far / (s_Far - s_Near), 0 };
        std::memcpy(out.View, view, sizeof(view));
        std::memcpy(out.Projection, projection, sizeof(projection));
        return out;
    }

    // the same camera turned a quarter, looking along +x
    blackout::SceneCamera turned(float x, float y, float z)
    {
        auto out = camera(x, y, z);
        const float view[16]{ 0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, 0, z, -y, -x, 1 };
        std::memcpy(out.View, view, sizeof(view));
        return out;
    }

    Pixel at(const std::vector<Pixel>& pixels, UINT x, UINT y)
    {
        return pixels[y * s_Width + x];
    }

    bool untouched(Pixel p)
    {
        return std::abs(p.R - 128) <= 1 && std::abs(p.G - 128) <= 1 && std::abs(p.B - 128) <= 1;
    }

    bool green(Pixel p)
    {
        return p.G > p.R + 50 && p.G > p.B + 50;
    }

    bool blue(Pixel p)
    {
        return p.B > p.R + 50 && p.B > p.G + 20;
    }

    bool red(Pixel p)
    {
        return p.R > p.G + 50 && p.R > p.B + 50;
    }

    bool yellow(Pixel p)
    {
        return p.R > p.B + 50 && p.G > p.B + 40;
    }

    void run(Host& host, UINT samples)
    {
        rt::Renderer renderer;
        using enum rt::DebugView::Mode;
        const rt::RenderOptions alignment{ true, Alignment }, geometry{ true, Geometry };
        // a wall 10 ahead of a camera away from the origin, covering the left half of the view
        const auto eye = camera(100, 20, -300);
        rt::UnitMeshes meshes{};
        meshes[1] = quad(80, 100, 0, 40, -290);

        auto image = host.render(samples, 10, renderer, meshes, alignment, eye);
        if (renderer.support() != rt::Support::Available)
        {
            std::printf("SKIPPED: no DirectX Raytracing 1.1 with shader model 6.5\n");
            std::exit(77);
        }
        check(green(at(image, 20, 64)), "alignment: matching depth is green");
        check(blue(at(image, 108, 64)), "alignment: drawn pixels without geometry are blue");
        check(yellow(at(host.render(samples, 5, renderer, meshes, alignment, eye), 20, 64)), "alignment: a nearer drawn surface is yellow");
        check(red(at(host.render(samples, 20, renderer, meshes, alignment, eye), 20, 64)), "alignment: nearer traced geometry is red");
        check(untouched(at(host.render(samples, 0, renderer, meshes, alignment, eye), 20, 64)), "alignment: sky is left alone");

        image = host.render(samples, 10, renderer, meshes, geometry, eye);
        check(!untouched(at(image, 20, 64)) && at(image, 20, 64).R > 80, "geometry: the wall is shaded");
        check(at(image, 108, 64).R < 20 && at(image, 108, 64).B < 40, "geometry: misses are dark");

        // a second unit streams in over the right half, then the first leaves
        meshes[0] = quad(100, 120, 0, 40, -290);
        image = host.render(samples, 10, renderer, meshes, alignment, eye);
        check(green(at(image, 20, 64)) && green(at(image, 108, 64)), "streaming: both units are traced");
        meshes[1] = nullptr;
        image = host.render(samples, 10, renderer, meshes, alignment, eye);
        check(blue(at(image, 20, 64)) && green(at(image, 108, 64)), "streaming: a unit that left is gone");
        check(untouched(at(host.render(samples, 10, renderer, {}, alignment, eye), 108, 64)), "streaming: nothing is drawn without units");
        check(untouched(at(host.render(samples, 10, renderer, meshes, { false, Alignment }, eye), 108, 64)), "turned off, nothing is drawn");
        // a wall 10 ahead of the turned camera, again covering the left half of the view
        auto side = std::make_shared<rt::UnitMesh>();
        side->Positions = { 110, 0, -280, 110, 0, -300, 110, 40, -300, 110, 40, -280 };
        side->Indices = { 0, 1, 2, 0, 2, 3 };
        image = host.render(samples, 10, renderer, { side }, alignment, turned(100, 20, -300));
        check(green(at(image, 20, 64)) && blue(at(image, 108, 64)), "turned camera: the wall is where it is drawn");
        std::printf("passed with %u samples\n", samples);
    }
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    Host host;
    run(host, 1);
    run(host, 4);
    return 0;
}
