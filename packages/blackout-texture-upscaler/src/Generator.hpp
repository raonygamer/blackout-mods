#pragma once
#include "Cache.hpp"
#include "Options.hpp"
#include <atomic>
#include <blackout/Textures.hpp>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace upscaler
{
    class Engine;

    enum class Phase
    {
        Reading, // the disc and the cache
        Idle,
        Starting, // the device and the network
        Generating,
        Stopping,
        Deleting
    };

    struct Progress
    {
        upscaler::Phase Phase;
        std::uint32_t Ready, Total; // textures in the cache and on the disc that are upscaled
        std::uint64_t Bytes;        // of every profile's cache
        std::string Problem;        // why the last run ended early, empty otherwise
    };

    // Owns the thread that reads the disc's textures, upscales the pictures the cache lacks and writes them there. Every
    // method returns at once and may be called from the menu.
    class Generator
    {
    public:
        Generator(const blackout::ModAPI& api, Cache& cache, std::filesystem::path models, std::filesystem::path root, const Options& options);
        Generator(const Generator&) = delete;
        Generator& operator=(const Generator&) = delete;
        // stops after the texture in hand
        ~Generator();

        void configure(const Options& options);
        void generate();
        void stop();
        void erase();
        Progress progress() const;

    private:
        struct Texture
        {
            std::uint32_t Index;
            std::uint64_t Key;
            std::uint32_t Levels; // mips the game stores
            bool Mask;            // the alpha gates a reflection
            std::vector<std::string> Paths;
        };

        void run(std::stop_token stop);
        void readDisc();
        void readCache(const Options& options);
        void upscaleMissing(const Options& options, std::stop_token stop);
        bool upscale(Engine& engine, const blackout::TextureCatalog& catalog, const Options& options, const Texture& texture);
        void eraseCache();
        std::uint64_t size() const;
        void fail(const std::string& problem);

        const blackout::ModAPI& m_API;
        Cache& m_Cache;
        const std::filesystem::path m_Models, m_Root;
        // the worker's
        std::vector<Texture> m_Textures;
        std::unordered_map<std::uint64_t, std::filesystem::path> m_Images; // by pixels and treatment, this run
        // shared
        mutable std::mutex m_Mutex;
        std::condition_variable_any m_Wake;
        Options m_Options;
        bool m_Reload{ true }, m_Generate{}, m_Erase{};
        std::string m_Problem;
        std::atomic<Phase> m_Phase{ Phase::Reading };
        std::atomic<bool> m_Stop{};
        std::atomic<std::uint32_t> m_Ready{}, m_Total{};
        std::atomic<std::uint64_t> m_Bytes{};
        std::jthread m_Worker;
    };
}
