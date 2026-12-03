#include "LevelScene.hpp"
#include <format>

namespace rt
{
    bool LevelScene::readGuest(std::uint32_t address, void* out, std::size_t size) const
    {
        return m_API.ReadGuest(address, out, size) != 0;
    }

    void LevelScene::update()
    {
        std::uint32_t world{};
        if (!readGuest(retail::World::Current, &world, sizeof(world)))
            world = 0;
        for (std::size_t i = 0; i < retail::UnitSlot::Count; ++i)
        {
            Loaded now{};
            if (world)
            {
                struct
                {
                    std::uint32_t State;
                    std::int32_t Requested, Current;
                    std::uint32_t Data;
                } slot{};

                const auto address = static_cast<std::uint32_t>(world + offsetof(retail::World, Slots) + i * sizeof(retail::UnitSlot));
                if (readGuest(address, &slot, sizeof(slot)) && slot.State == retail::UnitSlot::Active && slot.Data)
                    now = { slot.Data, slot.Current };
            }
            if (now.Data == m_Loaded[i].Data && now.Unit == m_Loaded[i].Unit)
                continue;
            m_Loaded[i] = now;
            auto mesh = std::make_shared<UnitMesh>();
            const bool read = now.Data && UnitMesh::read(now.Data, [this](std::uint32_t address, void* out, std::size_t size)
            {
                return readGuest(address, out, size);
            }, *mesh);
            if (read)
                m_API.Log(std::format("unit {} in slot {}: {} triangles", now.Unit, i, mesh->triangles()).c_str());
            else if (now.Data)
                m_API.Log(std::format("unit {} in slot {} has no readable geometry", now.Unit, i).c_str());
            publish(i, read ? std::move(mesh) : nullptr);
        }
    }

    void LevelScene::clear()
    {
        m_Loaded = {};
        for (std::size_t i = 0; i < retail::UnitSlot::Count; ++i)
            publish(i, nullptr);
    }

    void LevelScene::publish(std::size_t slot, std::shared_ptr<const UnitMesh> mesh)
    {
        std::lock_guard lock(m_Mutex);
        m_Meshes[slot] = std::move(mesh);
    }

    UnitMeshes LevelScene::meshes() const
    {
        std::lock_guard lock(m_Mutex);
        return m_Meshes;
    }
}
