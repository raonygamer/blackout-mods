#pragma once
#include "ImageOps.hpp"
#include "Options.hpp"
#include <filesystem>
#include <memory>
#include <string>

class RealESRGAN;

namespace upscaler
{
    // Real-ESRGAN on a Vulkan device, linked into the module. It holds the device and the network from open() until it
    // is destroyed. One at a time, used from one thread.
    class Engine
    {
    public:
        Engine();
        Engine(const Engine&) = delete;
        Engine& operator=(const Engine&) = delete;
        ~Engine();

        // empty on success, otherwise what to tell the player
        std::string open(const std::filesystem::path& models, const Options& options);
        // the image at the options' scale
        bool upscale(const Pixels& image, bool repeats, Pixels& result);

    private:
        std::unique_ptr<RealESRGAN> m_Network;
        bool m_Instance{};
        std::uint32_t m_Scale{}, m_ModelScale{};
    };
}
