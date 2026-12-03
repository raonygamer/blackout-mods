#pragma once
#include <atomic>
#include <blackout/ModAPI.hpp>
#include <blackout/Textures.hpp>
#include <thread>
#include <unordered_set>

namespace development
{
    // Repaints every level texture of the disc as a chessboard, which makes distances and silhouettes easy to read.
    // Characters and weapons keep theirs.
    class ChessboardSkin
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static void release();
        static bool available();
        static bool enabled();
        static bool preparing();
        static void setEnabled(bool enabled);

    private:
        static ChessboardSkin s_Instance;
        const blackout::ModAPI* m_API{};
        std::atomic<bool> m_Enabled{}, m_Ready{}, m_Stop{}, m_Started{};
        std::atomic<std::uint64_t> m_Revision{ 1 };
        std::unordered_set<std::uint64_t> m_Level; // written by the worker before m_Ready is set
        std::thread m_Worker;
        void collect();
        static bool wants(const blackout::TextureInfo& texture);
        static bool load(const blackout::TextureInfo& texture, const blackout::TextureImage& original, const blackout::TextureOutput& output);
        static std::uint64_t revision();
    };
}
