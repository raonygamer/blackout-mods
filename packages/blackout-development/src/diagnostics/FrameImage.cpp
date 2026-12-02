#include "FrameImage.hpp"
#include <cstdio>
#include <windows.h>

namespace development
{
    void FrameImage::save(const std::filesystem::path& path, const blackout::TraceReadback& reader, const blackout::TraceTarget& target, float scale)
    {
        struct Image
        {
            const std::filesystem::path& Path;
            std::uint32_t Width, Height;
        } image{ path, target.GuestWidth, target.GuestHeight };

        reader.read(target, scale, &image, [](void* context, const std::uint8_t* pixels, std::size_t size)
        {
            const auto& image = *static_cast<Image*>(context);
            constexpr DWORD offset = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
            if (size > UINT32_MAX - offset || size != std::uint64_t(image.Width) * image.Height * 4)
                return;
            BITMAPFILEHEADER fileHeader{ 0x4D42, offset + static_cast<DWORD>(size), 0, 0, offset };
            BITMAPINFOHEADER info{ sizeof(info), static_cast<LONG>(image.Width), -static_cast<LONG>(image.Height), 1, 32, BI_RGB, static_cast<DWORD>(size) };
            if (FILE* file = _wfopen(image.Path.c_str(), L"wb"))
            {
                const bool written = std::fwrite(&fileHeader, sizeof(fileHeader), 1, file) == 1 && std::fwrite(&info, sizeof(info), 1, file) == 1 && std::fwrite(pixels, 1, size, file) == size;
                if (std::fclose(file) != 0 || !written)
                {
                    std::error_code error;
                    std::filesystem::remove(image.Path, error);
                }
            }
        });
    }
}
