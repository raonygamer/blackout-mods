#include "Engine.hpp"
#include <algorithm>
#include <system_error>
#include <windows.h>

#include <gpu.h>
#include <realesrgan.h>

namespace upscaler
{
    namespace
    {
        // the margin upstream gives each tile, and the one given here to the whole texture
        constexpr std::uint32_t s_Margin = 10;

        // upstream's choice of tile from the memory the device has to spare, in megabytes
        int tileFor(std::uint32_t budget)
        {
            return budget > 1900 ? 200 : budget > 550 ? 100
                                     : budget > 190   ? 64
                                                      : 32;
        }
    }

    Engine::Engine() = default;

    Engine::~Engine()
    {
        m_Network.reset();
        if (m_Instance)
            ncnn::destroy_gpu_instance();
    }

    std::string Engine::open(const std::filesystem::path& models, const Options& options)
    {
        // the loader is bound on first use, so a machine without it gets this far
        static const HMODULE s_Loader = LoadLibraryW(L"vulkan-1.dll");
        if (!s_Loader)
            return "NO VULKAN LOADER";
        m_Instance = true;
        if (ncnn::create_gpu_instance() != 0 || ncnn::get_gpu_count() < 1)
            return "NO VULKAN DEVICE";
        const int device = options.Device < 0 ? ncnn::get_default_gpu_index() : options.Device;
        if (device >= ncnn::get_gpu_count())
            return "NO SUCH DEVICE";

        m_Scale = options.Scale;
        m_ModelScale = options.Model == Model::Fast ? options.Scale : 4;
        const auto name = options.Model == Model::General ? std::wstring(L"realesrgan-x4plus") : options.Model == Model::Anime ? std::wstring(L"realesrgan-x4plus-anime")
                                                                                                                               : L"realesr-animevideov3-x" + std::to_wstring(m_ModelScale);
        const auto parameters = models / (name + L".param"), weights = models / (name + L".bin");
        std::error_code error;
        // upstream reads on after failing to open either file
        if (!std::filesystem::is_regular_file(parameters, error) || !std::filesystem::is_regular_file(weights, error))
            return "MODEL FILES MISSING";

        auto network = std::make_unique<RealESRGAN>(device, options.Augment);
        network->load(parameters.wstring(), weights.wstring());
        network->scale = static_cast<int>(m_ModelScale);
        network->prepadding = s_Margin;
        const int tile = options.Tile ? options.Tile : tileFor(ncnn::get_gpu_device(device)->get_heap_budget());
        // smaller tiles leave the device to the game's own frames more often
        network->tilesize = options.Background && !options.Tile ? std::min(tile, 100) : tile;
        m_Network = std::move(network);
        return {};
    }

    bool Engine::upscale(const Pixels& image, bool repeats, Pixels& result)
    {
        if (!m_Network)
            return false;
        auto source = pad(image, s_Margin, repeats);
        Pixels output;
        output.resize(source.Width * m_ModelScale, source.Height * m_ModelScale);
        const ncnn::Mat in(static_cast<int>(source.Width), static_cast<int>(source.Height), source.Data.data(), std::size_t(4), 4);
        ncnn::Mat out(static_cast<int>(output.Width), static_cast<int>(output.Height), output.Data.data(), std::size_t(4), 4);
        // alpha stays zero where the device produced nothing, such as after it was lost
        std::fill(output.Data.begin(), output.Data.end(), std::uint8_t(0));
        if (m_Network->process(in, out) != 0)
            return false;
        output = crop(output, s_Margin * m_ModelScale);
        const bool visible = std::ranges::any_of(image.Data, [](std::uint8_t value)
        {
            return value != 0;
        });
        if (visible && std::ranges::all_of(output.Data, [](std::uint8_t value)
        {
            return value == 0;
        }))
            return false;
        result = shrink(output, image.Width * m_Scale, image.Height * m_Scale);
        return true;
    }
}
