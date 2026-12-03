#include "DDSFile.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <system_error>
#include <thread>
#include <vector>

#include <bc7enc.h>

namespace upscaler
{
    namespace
    {
        constexpr std::uint32_t s_BGRA8 = 87, s_BC7 = 98; // DXGI_FORMAT

        std::vector<std::uint8_t> encodeBC7(const Pixels& image, const Compression& compression)
        {
            static const bool s_Ready = []
            {
                bc7enc_compress_block_init();
                return true;
            }();
            static_cast<void>(s_Ready);
            bc7enc_compress_block_params settings;
            bc7enc_compress_block_params_init(&settings);
            settings.m_max_partitions_mode = std::min<std::uint32_t>(compression.Partitions, BC7ENC_MAX_PARTITIONS1);
            settings.m_uber_level = std::min<std::uint32_t>(compression.Refinement, BC7ENC_MAX_UBER_LEVEL);
            const std::uint32_t across = (image.Width + 3) / 4, down = (image.Height + 3) / 4;
            std::vector<std::uint8_t> blocks(std::size_t(across) * down * 16);
            const auto rows = [&](std::uint32_t first, std::uint32_t step)
            {
                for (std::uint32_t by = first; by < down; by += step)
                    for (std::uint32_t bx = 0; bx < across; ++bx)
                    {
                        std::uint8_t texels[16 * 4];
                        for (std::uint32_t i = 0; i < 16; ++i)
                        {
                            const auto x = std::min(bx * 4 + i % 4, image.Width - 1), y = std::min(by * 4 + i / 4, image.Height - 1);
                            const auto* from = image.Data.data() + (std::size_t(y) * image.Width + x) * 4;
                            const std::uint8_t rgba[]{ from[2], from[1], from[0], from[3] };
                            std::memcpy(texels + i * 4, rgba, 4);
                        }
                        bc7enc_compress_block(blocks.data() + (std::size_t(by) * across + bx) * 16, texels, &settings);
                    }
            };
            // by default a share of the processor, leaving the rest to the game
            const auto share = compression.Threads ? compression.Threads : std::clamp(std::thread::hardware_concurrency() / 4, 1u, 4u);
            const auto workers = down < 16 ? 1u : std::min(share, down);
            {
                std::vector<std::jthread> threads;
                for (std::uint32_t i = 1; i < workers; ++i) threads.emplace_back(rows, i, workers);
                rows(0, workers);
            }
            return blocks;
        }
    }

    bool writeDDS(const std::filesystem::path& path, const Pixels& image, std::uint32_t levels, const Compression& compression)
    {
        const bool compress = compression.BC7 && image.Width % 4 == 0 && image.Height % 4 == 0;
        std::uint32_t chain = 1;
        while ((std::max(image.Width, image.Height) >> chain) != 0) ++chain;
        levels = std::clamp(levels, 1u, chain);
        std::array<std::uint32_t, 37> header{};
        header[0] = 0x20534444; // "DDS "
        header[1] = 124;
        header[2] = 0x21007; // caps, height, width, pixel format, mip count
        header[3] = image.Height;
        header[4] = image.Width;
        header[7] = levels;
        header[19] = 32;
        header[20] = 4;          // a four character code
        header[21] = 0x30315844; // "DX10"
        header[27] = 0x401008;   // texture with mips
        header[32] = compress ? s_BC7 : s_BGRA8;
        header[33] = 3; // two dimensional
        header[35] = 1;

        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        auto partial = path;
        partial += ".part";
        {
            std::ofstream file(partial, std::ios::binary | std::ios::trunc);
            file.write(reinterpret_cast<const char*>(header.data()), sizeof(header));
            Pixels level = image;
            for (std::uint32_t i = 0; i < levels; ++i)
            {
                if (i)
                    level = shrink(level, std::max(1u, image.Width >> i), std::max(1u, image.Height >> i));
                const auto bytes = compress ? encodeBC7(level, compression) : level.Data;
                file.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
            }
            if (!file.flush())
            {
                file.close();
                std::filesystem::remove(partial, error);
                return false;
            }
        }
        std::filesystem::rename(partial, path, error);
        return !error;
    }
}
