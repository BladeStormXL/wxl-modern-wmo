// SPDX-License-Identifier: GPL-3.0-or-later
// What a root of a newer client keeps beside the client's CMapObj: its FileDataID tables, what its materials held
// before the client wrote its handles, and the groups left out.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    /// The texture ids a material names past its first two (texture_3, color_2, flags_2, then its four runtime words), for
    /// the newer shaders that read up to nine textures.
    inline constexpr uint32_t kExtraIds = 7;

    /// A material's runtime area (+0x38, +0x3C, where the client keeps its two texture handles) and its shader as
    /// the file gives them, kept before the client writes there, with the textures our programs read past the client's.
    struct MaterialSide
    {
        uint32_t runtime[2];
        uint32_t shader;
        uint32_t extra[kExtraIds];       ///< the ids of the slots 2 to 8 (slot 1 is texture_2)
        uint32_t extraCount;             ///< how many of them the file holds
        client::CTexture* textures[9];      ///< slot k, loaded for the programs that read it (slot 0 is the client's); null: none
    };

    struct RootSide
    {
        const client::CMapObj* root = nullptr;
        bool textureIds = false;              ///< MOMT texture fields are FileDataIDs (no MOTX)
        bool doodadIds = false;               ///< MODD names index MODI (FileDataIDs), or the root names none
        const uint32_t* groupIds = nullptr;   ///< GFID: the base groups first, then each lod's
        uint32_t groupIdCount = 0;
        uint32_t groups = 0;                  ///< MOHD's group count (GFID's level stride)
        uint32_t levels = 1;                  ///< MOHD numLod (the base included), as far as GFID holds them; 1 without LODs
        bool lodFlag = false;                 ///< MOHD 0x10: the root has LOD groups
        const uint8_t* groupInfo2 = nullptr;  ///< MGI2 (8-byte records: flags2, lodIndex): read, counted, not applied
        uint32_t groupInfo2Count = 0;
        const uint32_t* doodadIdList = nullptr; ///< MODI
        uint32_t doodadIdCount = 0;
        uint32_t skyboxId = 0;                ///< MOSI
        char* skyboxName = nullptr;           ///< MOSI's name, where the client's m_skybox points
        const float* doodadColorScales = nullptr; ///< MDDI: one per MODD record
        uint32_t doodadColorScaleCount = 0;
        const uint8_t* globalAmbient = nullptr; ///< MAVG (48-byte records), or MAVD's first one without it
        uint32_t globalAmbientCount = 0;
        const uint8_t* doodadSetAmbient = nullptr; ///< MAVG alone: a record a doodad set
        uint32_t doodadSetAmbientCount = 0;
        const uint8_t* volumeAmbient = nullptr; ///< MAVD's first record (48 bytes)
        uint32_t lightCount = 0;              ///< MOLT records (48 bytes; the client's m_lightList)
        uint32_t materialCount = 0;
        MaterialSide* materials = nullptr;
        uint32_t refused[512 / 32] = {};      ///< groups left out (wide polys or indices, no BSP, cut short)
        /// Split groups (bind/SplitGroups.hpp): each group's parent plus one when it is a split child (0 otherwise), from
        /// its MOGP header as it is made; `split` once one is.
        uint16_t splitParentPlus1[512] = {};
        bool split = false;
        bool savedMaterials = false;

        bool Refused(uint32_t group) const { return group < 512 && (refused[group >> 5] >> (group & 31) & 1); }
        void Refuse(uint32_t group)
        {
            if (group < 512)
                refused[group >> 5] |= 1u << (group & 31);
        }
    };

    /// Room for a skybox name.
    inline constexpr uint32_t kSkyboxNameSize = 260;

    /// The side of a root of a newer client, made with room for its materials and, when it names its skybox by
    /// FileDataID, for that name (replacing a side the root had).
    RootSide* AttachRoot(const client::CMapObj* root, uint32_t materials, bool skyboxName = false);

    /// The side of a root, or null: a root of the client's own layout.
    RootSide* SideOf(const client::CMapObj* root);

    /// Closes the textures our programs loaded for a root's materials (before the client's own free of the root).
    void ReleaseTextures(const client::CMapObj* root);

    /// Releases a root's side when the client frees the root, and every side (the map goes).
    void ReleaseRoot(const client::CMapObj* root);
    void ReleaseAllRoots();

    /// Bytes a side holds beyond the root's file, and the sides alive.
    uint64_t SideBytes(const RootSide& side);
    uint32_t LiveRoots();
}
