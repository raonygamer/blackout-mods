#pragma once
#include <atomic>
#include <blackout/ModAPI.hpp>
#include <blackout/Textures.hpp>
#include <thread>
#include <unordered_set>

namespace rt
{
    // LIGHTMAPS switched off: every lightmap of the disc is replaced by its own average, so the baked shadows and
    // lamps go while each area keeps roughly its brightness. Runtime applies and undoes this while the game runs.
    class FlatLightmaps
    {
    public:
        static bool publish(const blackout::ModAPI& api);
        // starts finding the lightmaps, which takes a while: asked once the player can reach the switch, from the
        // thread that works the settings
        static void prepare();
        static void flatten(bool flat);
        static void release();

    private:
        void collect(std::stop_token stop);
        static bool wants(const blackout::TextureInfo& texture);
        static bool load(const blackout::TextureInfo& texture, const blackout::TextureImage& original, const blackout::TextureOutput& output);
        static std::uint64_t revision();

        static FlatLightmaps s_Instance;
        const blackout::ModAPI* m_API{};
        std::atomic<bool> m_Flat{}, m_Ready{};
        std::unordered_set<std::uint64_t> m_Lightmaps; // written by the worker until m_Ready
        std::jthread m_Worker;
    };
}
