#include "PickupCatalog.hpp"
#include "FreeCamera.hpp"
#include "PickupSpawner.hpp"
#include <algorithm>
#include <utility>

namespace development
{
    PickupCatalog PickupCatalog::s_Instance;

    bool PickupCatalog::initialize(const blackout::ModAPI& api)
    {
        static constexpr blackout::PickupTools s_Tools{ visit, request };
        s_Instance.m_API = &api;
        return api.publishService(blackout::PickupToolsService, &s_Tools);
    }

    void PickupCatalog::clear()
    {
        auto& self = s_Instance;
        std::lock_guard lock(self.m_Mutex);
        self.m_Snapshot.reset();
        self.m_Request.reset();
        self.m_Result = 0;
        self.m_Refresh = {};
    }

    void PickupCatalog::visit(unsigned category, void* context, void (*visitor)(void*, const blackout::PickupView&))
    {
        if (!visitor || category >= 5)
            return;
        auto& self = s_Instance;
        std::shared_ptr<const Snapshot> snapshot;
        blackout::PickupView view{};
        {
            std::lock_guard lock(self.m_Mutex);
            snapshot = self.m_Snapshot;
            view.Result = self.m_Result;
            view.Pending = self.m_Request.has_value();
        }
        if (snapshot)
        {
            const auto& choices = snapshot->Categories[category].Choices;
            view.Count = choices.size();
            view.Choices = choices.data();
            view.Generation = snapshot->Generation;
        }
        visitor(context, view);
    }

    bool PickupCatalog::request(unsigned category, unsigned variant, std::uint64_t generation)
    {
        auto& self = s_Instance;
        std::lock_guard lock(self.m_Mutex);
        const auto& snapshot = self.m_Snapshot;
        if (!snapshot || snapshot->Generation != generation || self.m_Request || category >= snapshot->Categories.size())
            return false;
        if (std::ranges::find(snapshot->Categories[category].Choices, variant, &blackout::PickupChoice::Variant) == snapshot->Categories[category].Choices.end())
            return false;
        self.m_Request = Selection{ category, variant, snapshot->Header };
        self.m_Result = 0;
        return true;
    }

    void PickupCatalog::refresh(const PickupData& data)
    {
        static constexpr std::array s_Fallback{ "Health pickup", "Ammunition", "Weapon", "Objective item", "Suppressor" };
        auto snapshot = std::make_shared<Snapshot>();
        snapshot->Header = data.identity();
        snapshot->Generation = ++m_Generation;
        for (unsigned kind = 0; kind < snapshot->Categories.size(); ++kind)
        {
            auto& category = snapshot->Categories[kind];
            const unsigned count = data.count(kind);
            category.Names.reserve(count);
            category.Choices.reserve(count);
            for (unsigned i = 0; i < count; ++i)
            {
                if (!data.available(kind, i))
                    continue;
                auto name = data.name(kind, i);
                if (name.empty())
                    name = std::string(s_Fallback[kind]) + " " + std::to_string(i + 1);
                category.Names.push_back(std::move(name));
                category.Choices.push_back({ i, category.Names.back().c_str() });
            }
        }
        std::lock_guard lock(m_Mutex);
        m_Snapshot = std::move(snapshot);
    }

    void PickupCatalog::update()
    {
        if (!FreeCamera::panelOpen())
            return;
        auto& self = s_Instance;
        const PickupData data(*self.m_API);
        const auto now = std::chrono::steady_clock::now();
        bool refresh;
        std::optional<Selection> selection;
        {
            std::lock_guard lock(self.m_Mutex);
            selection = std::exchange(self.m_Request, std::nullopt);
            refresh = !self.m_Snapshot || self.m_Snapshot->Header != data.identity() || now >= self.m_Refresh;
        }
        if (refresh && FreeCamera::current())
            self.m_WeaponModels.supply(*self.m_API);
        if (selection)
        {
            int result = -1;
            if (FreeCamera::current() && selection->Header == data.identity() && data.available(selection->Category, selection->Variant))
                result = PickupSpawner::spawn(selection->Category, selection->Variant);
            std::lock_guard lock(self.m_Mutex);
            self.m_Result = result;
        }
        if (refresh)
        {
            self.refresh(data);
            self.m_Refresh = now + std::chrono::seconds(1);
        }
    }
}
