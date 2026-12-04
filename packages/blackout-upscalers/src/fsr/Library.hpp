#pragma once
#include <api/include/dx12/ffx_api_dx12.h>
#include <filesystem>
#include <string>
#include <vector>

namespace upscalers
{
    // One of the upscalers AMD's library offers for a device.
    struct Version
    {
        std::uint64_t ID;
        std::string Name; // as AMD names it, starting with the version number
        int Major;
    };

    // AMD's FSR loader and the entry points taken from it. Stays loaded once loaded.
    class Library
    {
    public:
        // from the folder holding the loader and the upscaler libraries
        bool load(const std::filesystem::path& folder);

        // the frame generation library was there too
        bool generates() const
        {
            return m_Generates;
        }

        std::vector<Version> versions(ID3D12Device* device) const;

        PfnFfxCreateContext CreateContext{};
        PfnFfxDestroyContext DestroyContext{};
        PfnFfxConfigure Configure{};
        PfnFfxQuery Query{};
        PfnFfxDispatch Dispatch{};

    private:
        bool m_Generates{};
    };
}
