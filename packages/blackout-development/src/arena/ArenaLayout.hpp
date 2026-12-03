#pragma once
#include <array>
#include <blackout/GPointer.hpp>
#include <blackout/Padding.hpp>
#include <cstdint>

namespace development
{
    // The tree every level collision query walks. A root that is a leaf needs no branch nodes.
    struct CollisionTree
    {
        std::array<float, 4> Minimum, Maximum;
        std::uint32_t Branches, Leaves;
        std::uint8_t RootType; // 0xFF is a branch
        std::uint8_t Reserved;
        std::uint16_t RootIsBranch;
        std::uint32_t Compressed;
    };

    // The leaf form every query reads; one of them skips the plain float form. A vertex is three 16-bit steps
    // from the leaf's cell.
    struct CollisionLeaf
    {
        static constexpr float Cell = 500.f, Step = 1000.f / 65536.f; // metres
        std::uint32_t Polygons, Vertices;
        std::uint16_t Reserved;
        std::array<std::int8_t, 3> Origin;
        std::uint8_t Stride, Count, Unused;
    };

    // Vertex indices, 0xFF in the fourth for a triangle, then what the surface is. Every hit reports the latter.
    struct CollisionPolygon
    {
        static constexpr std::uint32_t PassedByShots = 0x10000000;
        std::array<std::uint8_t, 4> Vertices;
        std::uint32_t Surface;
    };

    struct CollisionData
    {
        blackout::Padding<0x08> BeforeTree;
        std::uint32_t Tree;
    };

    struct LevelMesh
    {
        static constexpr std::uint32_t Offset = 0x49D0, Count = 2, Size = 0x880; // within the world
        blackout::Padding<0x0C> BeforeCollision;
        blackout::GPointer<CollisionData> Collision;
        blackout::Padding<0x38 - 0x10> BeforeActive;
        std::uint8_t Active;
    };

    // A level vertex buffer as the batch draw receives it: a Direct3D resource followed by its draw records.
    struct DrawBatch
    {
        static constexpr std::uint32_t Draw = 0x172EB0;    // (batch, data, material, constants, data), callee pops
        static constexpr std::uint32_t Bucket = 0x176F60;  // draws one sorted queue of batches
        static constexpr std::uint32_t Objects = 0x173650; // moving things, drawn through the same batch draw
        static constexpr std::uint32_t Details = 0x177000; // the level mesh's instanced scenery, mesh part in EAX
        static constexpr std::uint32_t Glows = 0x175E90;   // additive level geometry, callee pops one argument
        std::uint32_t Common, Data, Lock, Records, RecordCount, Stride, Reserved[3];

        // the two vertex layouts of the level's units; anything else is left to draw
        bool level() const
        {
            return Stride == 24 || Stride == 28;
        }
    };

    struct DrawRecord
    {
        static constexpr std::uint32_t TriangleList = 5;
        std::array<float, 4> Maximum, Minimum;
        std::uint32_t Primitive, IndexCount, Indices, Reserved;
    };

    struct LevelVertex
    {
        std::array<float, 3> Position;
        std::array<float, 2> Surface, Light;
    };

    struct Material
    {
        std::uint8_t Class, Flags;
        static constexpr std::uint8_t Blended = 0x2E; // any blending or cut-out
    };

    static_assert(sizeof(CollisionTree) == 0x30 && offsetof(CollisionTree, RootType) == 0x28 && offsetof(CollisionTree, Compressed) == 0x2C);
    static_assert(sizeof(CollisionLeaf) == 0x10 && offsetof(CollisionLeaf, Origin) == 0x0A && offsetof(CollisionLeaf, Stride) == 0x0D && sizeof(CollisionPolygon) == 8);
    static_assert(offsetof(CollisionData, Tree) == 0x08 && offsetof(LevelMesh, Collision) == 0x0C && offsetof(LevelMesh, Active) == 0x38);
    static_assert(sizeof(DrawBatch) == 0x24 && offsetof(DrawBatch, Records) == 0x0C && offsetof(DrawBatch, Stride) == 0x14);
    static_assert(sizeof(DrawRecord) == 0x30 && offsetof(DrawRecord, Primitive) == 0x20 && offsetof(DrawRecord, Indices) == 0x28);
    static_assert(sizeof(LevelVertex) == 28 && sizeof(Material) == 2);
}
