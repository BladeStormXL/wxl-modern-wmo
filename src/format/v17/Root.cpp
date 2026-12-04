// SPDX-License-Identifier: GPL-3.0-or-later
// The chunks of the root file, version 17: layouts held over the whole corpus.

#include "format/Tables.hpp"

#include "wxl/formats/Chunks.hpp"

namespace wxl_modern_wmo::format::v17
{
    using wxl::formats::Tag;

    constexpr FileKind R = FileKind::Root;
    constexpr Scope T = Scope::Top;
    constexpr Destination C = Destination::Client, E = Destination::Extension;

    const Handler kRoot[] = {
        {R, T, Tag("MVER"), 17, 0, 4, C, "Version"},
        {R, T, Tag("MOHD"), 17, 0, 64, C, "Header"},
        {R, T, Tag("MOTX"), 17, 0, 0, C, "TextureNames"},
        {R, T, Tag("MOMT"), 17, 64, 0, C, "Materials"},
        {R, T, Tag("MOGN"), 17, 0, 0, C, "GroupNames"},
        {R, T, Tag("MOGI"), 17, 32, 0, C, "GroupInfo"},
        {R, T, Tag("MOSB"), 17, 0, 0, C, "SkyboxName"},
        {R, T, Tag("MOSI"), 17, 0, 4, C, "SkyboxFileDataId"},
        {R, T, Tag("MOPV"), 17, 12, 0, C, "PortalVertices"},
        {R, T, Tag("MOPT"), 17, 20, 0, C, "Portals"},
        {R, T, Tag("MOPR"), 17, 8, 0, C, "PortalRefs"},
        {R, T, Tag("MOVV"), 17, 12, 0, C, "VisibleBlockVertices"},
        {R, T, Tag("MOVB"), 17, 4, 0, C, "VisibleBlocks"},
        {R, T, Tag("MOLT"), 17, 48, 0, C, "Lights"},
        {R, T, Tag("MODS"), 17, 32, 0, C, "DoodadSets"},
        {R, T, Tag("MODN"), 17, 0, 0, C, "DoodadNames"},
        {R, T, Tag("MODI"), 17, 4, 0, C, "DoodadFileDataIds"},
        {R, T, Tag("MODD"), 17, 40, 0, C, "DoodadDefs"},
        {R, T, Tag("MFOG"), 17, 48, 0, C, "Fogs"},
        {R, T, Tag("MCVP"), 17, 16, 0, C, "ConvexVolumePlanes"},
        {R, T, Tag("GFID"), 17, 4, 0, C, "GroupFileDataIds"},
        {R, T, Tag("MDDI"), 17, 4, 0, C, "DoodadColorScales"},
        {R, T, Tag("MAVG"), 17, 48, 0, C, "GlobalAmbientVolumes"},
        {R, T, Tag("MAVD"), 17, 48, 0, E, "AmbientVolumes"},
        {R, T, Tag("MBVD"), 17, 128, 0, E, "AmbientBoxVolumes"},
        {R, T, Tag("MPVD"), 17, 4272, 0, E, "ParticulateVolumes"},
        {R, T, Tag("MFED"), 17, 16, 0, E, "FogExtras"},
        {R, T, Tag("MGI2"), 17, 8, 0, E, "GroupInfoLods"},
        {R, T, Tag("MNLD"), 17, 184, 0, E, "NewLights"},
        {R, T, Tag("MDDL"), 17, 0, 0, E, "DetailDoodadLayers"},
        {R, T, Tag("MOMX"), 17, 16, 0, E, "MaterialExtras"},
        {R, T, Tag("MOUV"), 17, 16, 0, E, "UvAnimations"},
        {R, T, Tag("MOLV"), 17, 100, 0, E, "LightExtras"},
        {R, T, Tag("MOPE"), 17, 16, 0, E, "PortalExtras"},
        {R, T, Tag("MFOB"), 17, 0, 0, E, "FogObjects"},
    };

    std::span<const Handler> RootHandlers() { return kRoot; }
}
