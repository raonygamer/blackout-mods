#pragma once
#include "LevelLayouts.hpp"
#include "UnitMesh.hpp"
#include <array>
#include <blackout/ModAPI.hpp>
#include <memory>
#include <mutex>

namespace rt
{
    using UnitMeshes = std::array<std::shared_ptr<const UnitMesh>, retail::UnitSlot::Count>;

    // Follows the units the game holds. update runs on the game thread, meshes on any.
    class LevelScene
    {
    public:
        explicit LevelScene(const blackout::ModAPI& api) :
            m_API(api)
        {
        }

        void update();
        void clear();
        UnitMeshes meshes() const;

    private:
        struct Loaded
        {
            std::uint32_t Data{};
            std::int32_t Unit{};
        };

        bool readGuest(std::uint32_t address, void* out, std::size_t size) const;
        void publish(std::size_t slot, std::shared_ptr<const UnitMesh> mesh);

        const blackout::ModAPI& m_API;
        std::array<Loaded, retail::UnitSlot::Count> m_Loaded{};
        mutable std::mutex m_Mutex;
        UnitMeshes m_Meshes;
    };
}
