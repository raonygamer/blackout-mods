#include "Generator.hpp"
#include "DDSFile.hpp"
#include "Engine.hpp"
#include <algorithm>
#include <blackout/ServiceRef.hpp>
#include <chrono>
#include <system_error>
#include <windows.h>

namespace upscaler
{
    namespace
    {
        namespace fs = std::filesystem;

        // textures that fail one after another mean the device is gone
        constexpr std::uint32_t s_MaximumFailures = 8;

        // Only pictures are upscaled. Lightmaps and reflection images are data the lighting depends on, and what no
        // material describes is left alone. A texture shared by several materials has all their roles.
        bool isPicture(std::uint32_t roles)
        {
            using Role = blackout::TextureRole;
            return (roles & Role::Colour) && !(roles & (Role::Lightmap | Role::Reflection));
        }

        // as many mips as keep the smallest the game stores, so minified surfaces and reflections filter as they did
        std::uint32_t levelsFor(const Pixels& result, const Pixels& original, std::uint32_t originalLevels)
        {
            const auto smallest = std::max(std::max(original.Width, original.Height) >> (std::max(originalLevels, 1u) - 1), 1u);
            std::uint32_t levels = 1;
            while ((std::max(result.Width, result.Height) >> levels) >= smallest) ++levels;
            return levels;
        }

        Fidelity fidelity(int percent, int passes)
        {
            return { static_cast<float>(percent) / 100.0f, passes };
        }

        Compression compression(const Options& options)
        {
            Compression result{ options.Compress };
            result.Partitions = options.Effort == Effort::Fast ? 0 : options.Effort == Effort::Normal ? 16
                                                                                                      : 64;
            result.Refinement = options.Effort == Effort::Best ? 4 : 0;
            result.Threads = static_cast<std::uint32_t>(options.Threads);
            return result;
        }

        fs::path utf8Path(const std::string& text)
        {
            return reinterpret_cast<const char8_t*>(text.c_str());
        }

        std::string utf8(const fs::path& path)
        {
            const auto text = path.u8string();
            return { reinterpret_cast<const char*>(text.data()), text.size() };
        }

        // one file under every name, or a copy where the file system has no hard links
        void share(const fs::path& file, const fs::path& other)
        {
            std::error_code error;
            if (fs::exists(other, error))
                return;
            fs::create_directories(other.parent_path(), error);
            fs::create_hard_link(file, other, error);
            if (error)
                fs::copy_file(file, other, error);
        }

        std::uint64_t pixelHash(const Pixels& image)
        {
            const blackout::GuestTexture texture{ 0, image.Width, image.Height, 1, image.Data.data(), image.Data.size(), nullptr };
            return blackout::textureKey(texture);
        }
    }

    Generator::Generator(const blackout::ModAPI& api, Cache& cache, fs::path models, fs::path root, const Options& options) :
        m_API(api),
        m_Cache(cache),
        m_Models(std::move(models)),
        m_Root(std::move(root)),
        m_Options(options),
        m_Worker([this](std::stop_token stop)
    {
        run(std::move(stop));
    })
    {
    }

    Generator::~Generator()
    {
        m_Stop = true;
        m_Worker.request_stop();
        m_Wake.notify_all();
    }

    void Generator::configure(const Options& options)
    {
        std::lock_guard lock(m_Mutex);
        const bool moved = options.profile() != m_Options.profile();
        m_Options = options;
        if (moved)
        {
            m_Reload = true;
            m_Problem.clear();
            m_Wake.notify_all();
        }
    }

    void Generator::generate()
    {
        std::lock_guard lock(m_Mutex);
        if (m_Phase != Phase::Idle || m_Reload || m_Erase)
            return;
        m_Generate = true;
        m_Stop = false;
        m_Problem.clear();
        m_Phase = Phase::Starting;
        m_Wake.notify_all();
    }

    void Generator::stop()
    {
        std::lock_guard lock(m_Mutex);
        if (m_Phase != Phase::Starting && m_Phase != Phase::Generating)
            return;
        m_Stop = true;
        m_Phase = Phase::Stopping;
    }

    void Generator::erase()
    {
        std::lock_guard lock(m_Mutex);
        if (m_Phase != Phase::Idle)
            return;
        m_Erase = true;
        m_Problem.clear();
        m_Phase = Phase::Deleting;
        m_Wake.notify_all();
    }

    Progress Generator::progress() const
    {
        std::lock_guard lock(m_Mutex);
        return { m_Phase, m_Ready, m_Total, m_Bytes, m_Problem };
    }

    void Generator::run(std::stop_token stop)
    {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        while (!stop.stop_requested())
        {
            Options options;
            bool reload{}, generate{}, erase{};
            {
                std::unique_lock lock(m_Mutex);
                if (!m_Wake.wait(lock, stop, [&]
                {
                    return m_Reload || m_Generate || m_Erase;
                }))
                    break;
                options = m_Options;
                reload = std::exchange(m_Reload, false);
                erase = !reload && std::exchange(m_Erase, false);
                generate = !reload && !erase && std::exchange(m_Generate, false);
                if (reload)
                    m_Phase = Phase::Reading;
            }
            try
            {
                if (reload)
                    readCache(options);
                else if (erase)
                {
                    eraseCache();
                    readCache(options);
                }
                else if (generate)
                    upscaleMissing(options, stop);
            }
            catch (const std::exception& error)
            {
                m_API.log((std::string("Texture Upscaler: ") + error.what()).c_str());
                fail("FAILED, SEE THE LOG");
            }
            std::lock_guard lock(m_Mutex);
            if (!m_Reload && !m_Generate && !m_Erase)
                m_Phase = Phase::Idle;
        }
    }

    void Generator::readDisc()
    {
        if (!m_Textures.empty())
            return;
        blackout::ServiceRef<blackout::TextureCatalog> catalog(m_API, blackout::TextureCatalogService);
        blackout::ServiceRef<blackout::TextureUsages> usages(m_API, blackout::TextureUsageService);
        if (!catalog || !usages)
            return;
        const auto count = catalog->count();
        for (std::uint32_t i = 0; i < count; ++i)
        {
            blackout::CatalogTexture entry{};
            blackout::TextureUsage usage{};
            if (!catalog->get(i, entry) || !entry.PathCount || !usages->get(i, usage) || !isPicture(usage.Roles))
                continue;
            m_Textures.push_back({ i, entry.Key, usage.Levels, (usage.Roles & blackout::TextureRole::ReflectionMask) != 0, { entry.Paths, entry.Paths + entry.PathCount } });
        }
        m_Total = static_cast<std::uint32_t>(m_Textures.size());
    }

    void Generator::readCache(const Options& options)
    {
        m_Cache.reset();
        m_Ready = 0;
        readDisc();
        if (m_Textures.empty())
        {
            fail("THE DISC HOLDS NO TEXTURES");
            return;
        }
        const auto folder = m_Root / options.profile();
        std::uint32_t ready = 0;
        for (const auto& texture : m_Textures)
        {
            const auto file = folder / utf8Path(texture.Paths.front() + ".dds");
            std::error_code error;
            if (!fs::is_regular_file(file, error))
                continue;
            m_Cache.add(texture.Key, utf8(file));
            ++ready;
        }
        m_Ready = ready;
        m_Bytes = size();
    }

    std::uint64_t Generator::size() const
    {
        double total = 0;
        std::error_code error;
        for (fs::recursive_directory_iterator entry(m_Root, error), end; !error && entry != end; entry.increment(error))
        {
            std::error_code ignored;
            if (!entry->is_regular_file(ignored))
                continue;
            const auto bytes = entry->file_size(ignored);
            const auto links = fs::hard_link_count(entry->path(), ignored);
            if (!ignored)
                total += double(bytes) / double(std::max<std::uintmax_t>(links, 1));
        }
        return static_cast<std::uint64_t>(total);
    }

    void Generator::upscaleMissing(const Options& options, std::stop_token stop)
    {
        blackout::ServiceRef<blackout::TextureCatalog> catalog(m_API, blackout::TextureCatalogService);
        if (!catalog)
            return;
        m_Images.clear();
        const auto started = std::chrono::steady_clock::now();
        Engine engine;
        if (const auto problem = engine.open(m_Models, options); !problem.empty())
        {
            fail(problem);
            return;
        }
        {
            std::lock_guard lock(m_Mutex);
            if (m_Phase == Phase::Starting)
                m_Phase = Phase::Generating;
        }
        std::uint32_t made = 0, failures = 0, failed = 0;
        for (const auto& texture : m_Textures)
        {
            if (m_Stop || stop.stop_requested())
                break;
            if (m_Cache.contains(texture.Key))
                continue;
            const auto begin = std::chrono::steady_clock::now();
            if (upscale(engine, *catalog, options, texture))
            {
                failures = 0;
                ++made;
            }
            else
            {
                ++failed;
                m_API.log(("Texture Upscaler: could not upscale " + texture.Paths.front()).c_str());
                if (++failures == s_MaximumFailures)
                {
                    fail("STOPPED AFTER REPEATED FAILURES");
                    break;
                }
            }
            // in the background the device rests in proportion to how long it worked
            if (options.Background && !m_Stop)
            {
                std::unique_lock lock(m_Mutex);
                const auto worked = std::min<std::chrono::steady_clock::duration>(std::chrono::steady_clock::now() - begin, std::chrono::seconds(2));
                m_Wake.wait_for(lock, stop, worked * options.Rest / 100, [&]
                {
                    return m_Stop.load();
                });
            }
        }
        m_Images.clear();
        m_Bytes = size();
        const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - started).count();
        m_API.log(("Texture Upscaler: " + std::to_string(made) + " textures upscaled and " + std::to_string(failed) + " failed in " + std::to_string(seconds) + " s").c_str());
    }

    bool Generator::upscale(Engine& engine, const blackout::TextureCatalog& catalog, const Options& options, const Texture& texture)
    {
        Pixels original;
        if (!catalog.read(texture.Index, &original, [](void* target, const blackout::TextureImage& image)
        {
            auto& pixels = *static_cast<Pixels*>(target);
            pixels.resize(image.Width, image.Height);
            for (std::uint32_t y = 0; y < image.Height; ++y)
                std::copy_n(image.Levels[0].Data + std::size_t(y) * image.Levels[0].Pitch, std::size_t(image.Width) * 4, pixels.Data.data() + std::size_t(y) * image.Width * 4);
        }) ||
            original.Data.empty())
            return false;
        const auto folder = m_Root / options.profile();
        const auto file = folder / utf8Path(texture.Paths.front() + ".dds");
        std::error_code error;
        // the same picture under another treatment is another file
        const auto hash = pixelHash(original) ^ (std::uint64_t(texture.Levels) << 1 | std::uint64_t(texture.Mask)) * 0x9e3779b97f4a7c15ull;
        if (const auto same = m_Images.find(hash); same != m_Images.end())
            share(same->second, file); // the same picture stored another way
        else
        {
            // what covers a level repeats; the interface and the weapons end at their edges
            const bool repeats = texture.Paths.front().starts_with("levels/") && texture.Paths.front().find("/fpguns/") == std::string::npos;
            Pixels result;
            if (!engine.upscale(original, repeats, result))
                return false;
            restore(result, original, repeats, fidelity(options.Merge, options.MergePasses), texture.Mask ? fidelity(options.MaskMerge, options.MaskPasses) : fidelity(options.AlphaMerge, options.MergePasses));
            // the writer ends a chain at one texel
            const auto levels = options.FullMips ? UINT32_MAX : levelsFor(result, original, texture.Levels);
            if (!writeDDS(file, result, levels, compression(options)))
                return false;
            m_Images.emplace(hash, file);
            if (const auto written = fs::file_size(file, error); !error)
                m_Bytes += written;
        }
        if (!fs::is_regular_file(file, error))
            return false;
        for (std::size_t i = 1; i < texture.Paths.size(); ++i) share(file, folder / utf8Path(texture.Paths[i] + ".dds"));
        m_Cache.add(texture.Key, utf8(file));
        ++m_Ready;
        return true;
    }

    void Generator::eraseCache()
    {
        m_Cache.reset();
        m_Ready = 0;
        std::error_code error;
        // only what generating made: each profile's folder
        for (const auto& entry : fs::directory_iterator(m_Root, error))
        {
            std::error_code removal;
            if (entry.is_directory(removal))
                fs::remove_all(entry.path(), removal);
            if (removal)
                fail("SOME FILES COULD NOT BE DELETED");
        }
        m_Bytes = size();
    }

    void Generator::fail(const std::string& problem)
    {
        m_API.log(("Texture Upscaler: " + problem).c_str());
        std::lock_guard lock(m_Mutex);
        m_Problem = problem;
    }
}
