#pragma once
#include <blackout/Padding.hpp>
#include <cstddef>
#include <cstdint>

// US game image. See docs/research/level-geometry.md in the Blackout repository.
namespace rt::retail
{
    struct Unit
    {
        blackout::Padding<0x1C> BeforeZones;
        std::uint32_t Zones; // address once loaded
        blackout::Padding<0x90 - 0x20> BeforeCount;
        std::uint16_t ZoneCount, AfterCount;
    };

    struct Zone
    {
        blackout::Padding<0x10> BeforeBatches;
        std::uint32_t Batches, BatchCount;
        blackout::Padding<0x30 - 0x18> AfterBatches;
    };

    struct Batch
    {
        std::uint32_t Reserved, Material;
        std::uint32_t VertexCommon, VertexData, VertexLock; // a Direct3D vertex buffer
        std::uint32_t Draws, DrawCount, Stride, End;
    };

    struct Draw
    {
        float Maximum[3];
        std::uint32_t Reserved0;
        float Minimum[3];
        std::uint32_t Reserved1;
        std::uint32_t Primitive, IndexCount, Indices, Reserved2;
        static constexpr std::uint32_t TriangleList = 5, TriangleStrip = 6;
    };

    struct Material
    {
        std::uint8_t Class, Flags;
        static constexpr std::uint8_t Blended = 0x0E, CutOut = 0x20;
    };

    // One of the two places in the world a unit streams into.
    struct UnitSlot
    {
        std::uint32_t State;
        std::int32_t Requested, Current;
        std::uint32_t Data;
        blackout::Padding<0x880 - 0x10> Rest;
        static constexpr std::uint32_t Active = 0x1C;
        static constexpr std::size_t Count = 2;
    };

    struct World
    {
        static constexpr std::uint32_t Current = 0x2D45D4; // pointer
        blackout::Padding<0x49D0> BeforeSlots;
        UnitSlot Slots[UnitSlot::Count];
    };

    static_assert(offsetof(Unit, Zones) == 0x1C && offsetof(Unit, ZoneCount) == 0x90);
    static_assert(offsetof(Zone, Batches) == 0x10 && sizeof(Zone) == 0x30);
    static_assert(offsetof(Batch, VertexData) == 0x0C && offsetof(Batch, Stride) == 0x1C && sizeof(Batch) == 0x24);
    static_assert(offsetof(Draw, Primitive) == 0x20 && offsetof(Draw, Indices) == 0x28 && sizeof(Draw) == 0x30);
    static_assert(offsetof(World, Slots) == 0x49D0 && offsetof(World, Slots[1]) == 0x5250 && sizeof(UnitSlot) == 0x880);
}
