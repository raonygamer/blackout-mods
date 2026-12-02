#pragma once
#include "PickupData.hpp"
#include "assets/WeaponModels.hpp"
#include <blackout/DevelopmentTools.hpp>
#include <chrono>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

namespace development
{
    class PickupCatalog
    {
    public:
        static bool initialize(const blackout::ModAPI& api);
        static void update();
        static void clear();
        static void visit(unsigned category, void* context, void (*visitor)(void*, const blackout::PickupView&));
        static bool request(unsigned category, unsigned variant, std::uint64_t generation);

    private:
        struct Category
        {
            std::vector<std::string> Names;
            std::vector<blackout::PickupChoice> Choices;
        };

        struct Snapshot
        {
            std::array<Category, 5> Categories;
            std::uint64_t Generation{};
            std::uint32_t Header{};
        };

        struct Selection
        {
            unsigned Category, Variant;
            std::uint32_t Header;
        };

        static PickupCatalog s_Instance;
        const blackout::ModAPI* m_API{};
        WeaponModels m_WeaponModels;
        std::mutex m_Mutex;
        std::shared_ptr<const Snapshot> m_Snapshot;
        std::optional<Selection> m_Request;
        std::chrono::steady_clock::time_point m_Refresh{};
        std::uint64_t m_Generation{};
        int m_Result{};
        void refresh(const PickupData& data);
    };
}
