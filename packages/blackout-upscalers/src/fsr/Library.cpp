#include "Library.hpp"
#include <cstdlib>
#include <cstring>
#include <upscalers/include/ffx_upscale.h>

namespace upscalers
{
    bool Library::load(const std::filesystem::path& folder)
    {
        // the loader looks for the libraries of its effects by name, so they have to be there already
        const auto generator = LoadLibraryExW((folder / L"amd_fidelityfx_framegeneration_dx12.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        const auto upscaler = LoadLibraryExW((folder / L"amd_fidelityfx_upscaler_dx12.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        const auto loader = LoadLibraryExW((folder / L"amd_fidelityfx_loader_dx12.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!upscaler || !loader)
            return false;
        const auto find = [&](const char* name)
        {
            return reinterpret_cast<void*>(GetProcAddress(loader, name));
        };
        CreateContext = reinterpret_cast<PfnFfxCreateContext>(find("ffxCreateContext"));
        DestroyContext = reinterpret_cast<PfnFfxDestroyContext>(find("ffxDestroyContext"));
        Configure = reinterpret_cast<PfnFfxConfigure>(find("ffxConfigure"));
        Query = reinterpret_cast<PfnFfxQuery>(find("ffxQuery"));
        Dispatch = reinterpret_cast<PfnFfxDispatch>(find("ffxDispatch"));
        const bool loaded = CreateContext && DestroyContext && Configure && Query && Dispatch;
        m_Generates = loaded && generator;
        return loaded;
    }

    std::vector<Version> Library::versions(ID3D12Device* device) const
    {
        std::uint64_t count = 0;
        ffxQueryDescGetVersions query{};
        query.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
        query.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
        query.device = device;
        query.outputCount = &count;
        if (Query(nullptr, &query.header) != FFX_API_RETURN_OK || !count)
            return {};
        std::vector<std::uint64_t> ids(count);
        std::vector<const char*> names(count);
        query.versionIds = ids.data();
        query.versionNames = names.data();
        if (Query(nullptr, &query.header) != FFX_API_RETURN_OK)
            return {};
        std::vector<Version> out;
        for (std::uint64_t i = 0; i < count; ++i)
        {
            const char* name = names[i] ? names[i] : "";
            const char* digit = std::strpbrk(name, "0123456789");
            out.push_back({ ids[i], name, digit ? std::atoi(digit) : 0 });
        }
        return out;
    }
}
