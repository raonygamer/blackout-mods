#include "render/Renderer.hpp"
#include <algorithm>
#include <cmath>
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
            const auto stored = [](float distance)
            {
                return distance > 0 ? s_Far / (s_Far - s_Near) * (1 - s_Near / distance) : 1;
            };
            Commands->ClearDepthStencilView(depthView, D3D12_CLEAR_FLAG_DEPTH, stored(drawnDepth), 0, 0, nullptr);
            if (!Thin.empty())
                Commands->ClearDepthStencilView(depthView, D3D12_CLEAR_FLAG_DEPTH, stored(ThinDepth), 0, static_cast<UINT>(Thin.size()), Thin.data());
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
        // parts of the drawn depth holding a surface at their own distance, absent from the traced scene
        std::vector<D3D12_RECT> Thin;
        float ThinDepth{};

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

    // the mean and spread of the red channel over a block
    std::pair<double, double> block(const std::vector<Pixel>& pixels, UINT left, UINT top, UINT size)
    {
        double sum = 0, squares = 0;
        for (UINT y = top; y < top + size; ++y)
            for (UINT x = left; x < left + size; ++x)
            {
                const double value = at(pixels, x, y).R;
                sum += value;
                squares += value * value;
            }
        const double mean = sum / (size * size);
        return { mean, std::sqrt(std::max(0.0, squares / (size * size) - mean * mean)) };
    }

    // A wall 10 ahead facing the camera, which is also what the depth shows, and a fin standing 1.5 out from
    // it along the middle, seen edge on: the wall beside the fin is occluded, far from it open.
    void occlusion(Host& host, UINT samples, rt::Quality quality)
    {
        rt::Renderer renderer;
        rt::RenderOptions options{ true };
        options.Occlusion = true;
        options.Quality = quality;
        const auto wall = quad(70, 130, -10, 50, -290);
        auto fin = std::make_shared<rt::UnitMesh>(*wall);
        const float positions[]{ 100, -10, -290, 100, -10, -291.5f, 100, 50, -291.5f, 100, 50, -290 };
        fin->Positions.insert(fin->Positions.end(), std::begin(positions), std::end(positions));
        for (const std::uint32_t index : { 0u, 1u, 2u, 0u, 2u, 3u })
            fin->Indices.push_back(4 + index);

        auto eye = camera(100, 20, -300);
        const auto settle = [&](const rt::UnitMeshes& meshes, int frames)
        {
            std::vector<Pixel> image;
            for (int i = 0; i < frames; ++i)
                image = host.render(samples, 10, renderer, meshes, options, eye);
            return image;
        };
        const auto flat = settle({ wall }, 12);
        check(std::abs(block(flat, 8, 56, 16).first - 128) <= 3 && std::abs(block(flat, 56, 56, 16).first - 128) <= 3, "occlusion: an open wall does not shadow itself");

        // an upright and a level wire, one pixel wide, just in front of the wall: no surface direction can be
        // told from their depth, so they must not be traced as one
        host.Thin = { { 40, 0, 41, s_Height }, { 0, 90, s_Width, 91 } };
        host.ThinDepth = 9.8f;
        const auto wired = settle({ wall }, 12);
        host.Thin.clear();
        const auto upright = block(wired, 40, 40, 1).first, level = block(wired, 80, 90, 1).first, behind = block(wired, 36, 40, 3).first;
        std::printf("wires: upright %.1f, level %.1f, wall beside %.1f\n", upright, level, behind);
        check(std::abs(upright - 128) <= 6 && std::abs(level - 128) <= 6, "occlusion: thin geometry is not darkened");
        check(std::abs(behind - 128) <= 3, "occlusion: nor is the wall beside it");

        // The expected values integrate the fin's share of the cosine weighted hemisphere at those pixels. The
        // filter softens the peak close to the fin, more so at the lower qualities.
        const auto image = settle({ fin }, 24);
        const auto close = block(image, 65, 48, 2), beside = block(image, 68, 48, 3), away = block(image, 112, 56, 12);
        std::printf("quality %u, %u samples: close %.1f (expected 81), beside %.1f (expected 108), away %.1f, spread %.2f\n", static_cast<unsigned>(quality), samples, close.first, beside.first, away.first, away.second);
        check(close.first > 75 && close.first < 102, "occlusion: close beside the fin");
        check(std::abs(beside.first - 108) < 8, "occlusion: further beside the fin");
        check(std::abs(away.first - 128) <= 3, "occlusion: the wall away from it keeps its colour");
        check(away.second < 4, "occlusion: the open wall is free of noise");
        check(std::abs(block(image, 61, 48, 2).first - close.first) < 10, "occlusion: both sides of the fin are alike");

        // down a column the geometry is the same, so what differs is noise the filter left
        double sum = 0, squares = 0;
        for (UINT y = 16; y < 112; ++y)
        {
            sum += at(image, 66, y).R;
            squares += double(at(image, 66, y).R) * at(image, 66, y).R;
        }
        check(std::sqrt(std::max(0.0, squares / 96 - sum / 96 * (sum / 96))) < 3, "occlusion: occluded surfaces are free of noise");

        // sideways movement: the occlusion stays with the wall, now left of the middle
        for (int i = 1; i <= 8; ++i)
        {
            eye = camera(100 + i * 0.05f, 20, -300);
            host.render(samples, 10, renderer, { fin }, options, eye);
        }
        const auto moved = host.render(samples, 10, renderer, { fin }, options, eye);
        const auto followed = block(moved, 60, 48, 2).first, left = block(moved, 66, 48, 2).first;
        std::printf("moved: beside %.1f, where it was %.1f, spread %.2f\n", followed, left, block(moved, 112, 56, 12).second);
        check(followed < 100 && left > followed + 8, "occlusion: it follows the camera");
        check(block(moved, 112, 56, 12).second < 5, "occlusion: moving stays free of noise");

        check(untouched(at(host.render(samples, 0, renderer, { fin }, options, eye), 20, 64)), "occlusion: sky is left alone");
        options.Debug = rt::DebugView::Mode::Occlusion;
        check(at(settle({ fin }, 8), 112, 64).R > 240, "occlusion view: open surfaces are white");
        options.Debug = rt::DebugView::Mode::Off;
        options.Strength = 0.25f;
        eye = camera(100, 20, -300);
        check(block(settle({ fin }, 16), 65, 48, 2).first > close.first + 12, "occlusion: less strength darkens less");
        options.Occlusion = false;
        check(untouched(at(host.render(samples, 10, renderer, { fin }, options, eye), 65, 49)), "occlusion: turned off, nothing is drawn");
        std::printf("occlusion passed with %u samples at quality %u\n", samples, static_cast<unsigned>(quality));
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
    using enum rt::Quality;
    for (const auto quality : { Low, Medium, High, Ultra })
        occlusion(host, 1, quality);
    occlusion(host, 4, Medium);
    return 0;
}
