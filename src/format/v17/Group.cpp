// SPDX-License-Identifier: GPL-3.0-or-later
// The chunks of a group file and of its distance groups, version 17: layouts held over the whole corpus.
// A distance group (_lodN) has a group's chunks; the client never asks for one, so all of it is the extension's.

#include "format/Tables.hpp"

#include "wxl/formats/Chunks.hpp"

#include <array>

namespace wxl_modern_wmo::format::v17
{
    using wxl::formats::Tag;

    namespace
    {
        constexpr Destination C = Destination::Client, E = Destination::Extension;

        struct Row
        {
            Scope scope;
            uint32_t tag, recordSize, fixedSize;
            Destination destination; ///< in a group file
            const char* name;
        };

        constexpr Row kRows[] = {
            {Scope::Top, Tag("MVER"), 0, 4, C, "Version"},
            {Scope::Top, Tag("MOGP"), 0, 0, C, "GroupHeader"},
            {Scope::Mogp, Tag("MOPY"), 2, 0, C, "Polys"},
            {Scope::Mogp, Tag("MPY2"), 4, 0, C, "WidePolys"},
            {Scope::Mogp, Tag("MOGX"), 0, 256, C, "QueryFaceStarts"},
            {Scope::Mogp, Tag("MOQG"), 4, 0, C, "QueryFaceGroundTypes"},
            {Scope::Mogp, Tag("MOVI"), 2, 0, C, "Indices"},
            {Scope::Mogp, Tag("MOVX"), 4, 0, C, "WideIndices"},
            {Scope::Mogp, Tag("MOVT"), 12, 0, C, "Vertices"},
            {Scope::Mogp, Tag("MONR"), 12, 0, C, "Normals"},
            {Scope::Mogp, Tag("MOTV"), 8, 0, C, "TexCoords"},
            {Scope::Mogp, Tag("MOBA"), 24, 0, C, "Batches"},
            {Scope::Mogp, Tag("MOLR"), 2, 0, C, "LightRefs"},
            {Scope::Mogp, Tag("MODR"), 2, 0, C, "DoodadRefs"},
            {Scope::Mogp, Tag("MOBN"), 16, 0, C, "BspNodes"},
            {Scope::Mogp, Tag("MOBR"), 2, 0, C, "BspFaces"},
            {Scope::Mogp, Tag("MOCV"), 4, 0, C, "VertexColors"},
            {Scope::Mogp, Tag("MLIQ"), 0, 0, C, "Liquid"},
            {Scope::Mogp, Tag("MOC2"), 4, 0, E, "LayerColors"},
            {Scope::Mogp, Tag("MOBS"), 24, 0, E, "ShadowBatches"},
            {Scope::Mogp, Tag("MOPB"), 24, 0, E, "PrepassBatches"},
            {Scope::Mogp, Tag("MDAL"), 0, 4, E, "AmbientColor"},
            {Scope::Mogp, Tag("MNLR"), 2, 0, E, "NewLightRefs"},
            {Scope::Mogp, Tag("MOLP"), 44, 0, E, "PointLights"},
            {Scope::Mogp, Tag("MOP2"), 96, 0, E, "PointLights2"},
            {Scope::Mogp, Tag("MOLS"), 56, 0, E, "SpotLights"},
            {Scope::Mogp, Tag("MLSP"), 8, 0, E, "PointLightSets"},
            {Scope::Mogp, Tag("MLSS"), 8, 0, E, "SpotLightSets"},
            {Scope::Mogp, Tag("MLSK"), 40, 0, E, "LightSetKeys"},
            {Scope::Mogp, Tag("MOPL"), 16, 0, E, "TerrainCuttingPlanes"},
            {Scope::Mogp, Tag("MOTA"), 2, 0, E, "Tangents"},
            {Scope::Mogp, Tag("MAVR"), 2, 0, E, "AmbientVolumeRefs"},
            {Scope::Mogp, Tag("MBVR"), 2, 0, E, "BoxVolumeRefs"},
            {Scope::Mogp, Tag("MFVR"), 2, 0, E, "FogVolumeRefs"},
            {Scope::Mogp, Tag("MPVR"), 2, 0, E, "ParticulateVolumeRefs"},
        };
        constexpr size_t kCount = sizeof kRows / sizeof kRows[0];

        constexpr std::array<Handler, kCount> Build(FileKind kind)
        {
            std::array<Handler, kCount> out{};
            for (size_t i = 0; i < kCount; ++i)
            {
                const Row& r = kRows[i];
                out[i] = {kind, r.scope, r.tag, 17, r.recordSize, r.fixedSize,
                          kind == FileKind::Lod ? E : r.destination, r.name};
            }
            return out;
        }

        constexpr std::array<Handler, kCount> kGroup = Build(FileKind::Group);
        constexpr std::array<Handler, kCount> kLod = Build(FileKind::Lod);
    }

    std::span<const Handler> GroupHandlers() { return kGroup; }
    std::span<const Handler> LodHandlers() { return kLod; }
}
