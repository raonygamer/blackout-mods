#include "Cache.hpp"
#include <cstring>

namespace upscaler
{
    void Cache::reset()
    {
        std::lock_guard lock(m_Mutex);
        m_Files.clear();
        ++m_Revision;
    }

    void Cache::add(std::uint64_t key, std::string path)
    {
        std::lock_guard lock(m_Mutex);
        m_Files.insert_or_assign(key, std::move(path));
        ++m_Added;
    }

    bool Cache::contains(std::uint64_t key) const
    {
        std::lock_guard lock(m_Mutex);
        return m_Files.contains(key);
    }

    void Cache::use(bool enabled)
    {
        std::lock_guard lock(m_Mutex);
        if (m_Enabled == enabled)
            return;
        m_Enabled = enabled;
        ++m_Revision;
    }

    bool Cache::path(std::uint64_t key, char* out, std::size_t size) const
    {
        std::lock_guard lock(m_Mutex);
        if (!m_Enabled)
            return false;
        const auto found = m_Files.find(key);
        if (found == m_Files.end() || found->second.size() >= size)
            return false;
        std::memcpy(out, found->second.c_str(), found->second.size() + 1);
        return true;
    }

    std::uint64_t Cache::revision() const
    {
        return m_Revision;
    }

    std::uint64_t Cache::arrivals()
    {
        const auto added = m_Added.load();
        const auto now = std::chrono::steady_clock::now();
        if (added != m_Announced && now - m_AnnouncedAt >= s_Batch)
        {
            m_Announced = added;
            m_AnnouncedAt = now;
        }
        return m_Announced;
    }
}
