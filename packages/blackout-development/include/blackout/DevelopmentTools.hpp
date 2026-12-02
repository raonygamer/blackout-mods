#pragma once
#include <cstddef>
#include <cstdint>

namespace blackout
{
    struct PickupChoice
    {
        unsigned Variant;
        const char* Label;
    };

    struct PickupView
    {
        const PickupChoice* Choices;
        std::size_t Count;
        std::uint64_t Generation;
        int Result;
        bool Pending;
    };

    struct PickupTools
    {
        void (*Visit)(unsigned category, void* context, void (*visitor)(void*, const PickupView&));
        bool (*Request)(unsigned category, unsigned variant, std::uint64_t generation);
    };

    inline constexpr char PickupToolsService[] = "development.pickups.1";
    inline constexpr char DebugControlsService[] = "debug.controls.3";

    struct DebugControls
    {
        bool (*Flying)();
        void (*SetFlying)(bool);
        void (*SetPanel)(bool);
        bool (*PanelOpen)();
        float (*Speed)();
        void (*SetSpeed)(float);
        std::uint32_t (*CurrentCamera)();
    };
}
