#pragma once
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

namespace upscaler
{
    // The files of the current profile, by texture. The generator fills it and the renderer asks it.
    class Cache
    {
    public:
        // forgets everything known, so textures drawn from it go back to the original
        void reset();
        // path is absolute UTF-8
        void add(std::uint64_t key, std::string path);
        bool contains(std::uint64_t key) const;
        void use(bool enabled);

        // for blackout::TextureFiles, on the render thread
        bool path(std::uint64_t key, char* out, std::size_t size) const;
        std::uint64_t revision() const;
        std::uint64_t arrivals();

    private:
        // files that arrive together are asked for together
        static constexpr std::chrono::milliseconds s_Batch{ 1000 };

        mutable std::mutex m_Mutex;
        std::unordered_map<std::uint64_t, std::string> m_Files;
        bool m_Enabled{ true };
        std::atomic<std::uint64_t> m_Revision{ 1 }, m_Added{};
        // the render thread's
        std::uint64_t m_Announced{};
        std::chrono::steady_clock::time_point m_AnnouncedAt;
    };
}
