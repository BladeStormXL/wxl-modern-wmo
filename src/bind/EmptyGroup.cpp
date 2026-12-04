// SPDX-License-Identifier: GPL-3.0-or-later
// A group the extension leaves out, kept as the client keeps a group with nothing in it.

#include "bind/EmptyGroup.hpp"

#include "wxl/offsets/CAaBsp.hpp"
#include "wxl/offsets/TSList.hpp"

namespace wxl_modern_wmo::bind
{
    namespace
    {
        namespace off = wxl::offsets;
        using SetBsp = void(__fastcall*)(client::CAaBsp*, void*, client::CAaBspNode*, uint32_t, uint16_t*, uint32_t, const client::CAaBox&);
        using LinkToTail = void(__fastcall*)(client::TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup*, void*, client::CMapObjGroup*);

        /// The flags that say a chunk is there: BSP, light map, vertex colours, lights, doodads, liquid, MORI/MORB, the
        /// second colours and texture coordinates, the third texture coordinates.
        constexpr uint32_t kChunkFlags = 0x1 | 0x2 | 0x4 | 0x200 | 0x800 | 0x1000 | 0x20000 | 0x1000000 | 0x2000000 | 0x40000000;
        constexpr uint32_t kUnreachable = 0x80;

        /// One leaf without faces (flags 0x4: leaf, no children), shared by every empty group; never written.
        client::CAaBspNode g_emptyLeaf = {0x4, 0xFFFF, 0xFFFF, 0, 0, 0.0f};
        uint16_t g_noFaces[1] = {0};
        char g_noName[1] = {0};
    }

    void MakeEmptyGroup(client::CMapObjGroup* group, client::CMapObj* parent, uint32_t index)
    {
        if (!group || !parent || (group->m_unkLoadedFlag & 1))
            return;
        group->m_parent = parent;
        uint32_t flags = kUnreachable;
        if (parent->m_groupInfo && index < static_cast<uint32_t>(parent->m_groupInfoCount))
        {
            const client::SMOGroupInfo& info = parent->m_groupInfo[index];
            flags |= info.m_flags & ~kChunkFlags;
            group->m_bbox = info.m_boundingBox;
        }
        group->m_flags = static_cast<int32_t>(flags);
        group->m_groupName = g_noName;
        group->m_portalStart = group->m_portalCount = 0;
        group->m_transparencyBatchesCount = group->m_intBatchCount = group->m_extBatchCount = 0;
        group->m_polyList = nullptr, group->m_indices = nullptr, group->m_stripIndices = nullptr;
        group->m_vertexList = nullptr, group->m_normalList = nullptr;
        group->m_textureVertexList = nullptr, group->m_textureVertexList2 = nullptr;
        group->m_batchList = nullptr, group->m_stripBatches = nullptr;
        group->m_lightRefList = nullptr, group->m_doodadRefList = nullptr;
        group->m_colorVertexList = nullptr, group->m_colorVertexListExtra = nullptr;
        group->m_liquidVertexList = nullptr, group->m_liquidTileList = nullptr;
        group->m_liquidType = 0;
        group->m_polyListSize = group->m_indicesCount = group->m_stripIndexCount = 0;
        group->m_vertexListCount = group->m_normalListCount = 0;
        group->m_textureVertexListCount = group->m_textureVertexList2Count = 0;
        group->m_batchListCount = group->m_lightRefListCount = group->m_doodadRefListCount = 0;
        group->m_colorVertexListSize = group->m_colorVertexListExtraSize = 0;
        reinterpret_cast<SetBsp>(off::CAaBsp::Set)(&group->m_cAaBspNodePtr1, nullptr, &g_emptyLeaf, 1, g_noFaces, 0, group->m_bbox);
        reinterpret_cast<LinkToTail>(
            off::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail)(
            &parent->m_mapObjGroupList, nullptr, group);
        // Loaded; nothing to attenuate at its portals; every batch (none) opaque.
        group->m_unkLoadedFlag = 0x1 | 0x2 | 0x4;
    }

    void GiveEmptyBsp(client::CMapObjGroup* group)
    {
        reinterpret_cast<SetBsp>(off::CAaBsp::Set)(&group->m_cAaBspNodePtr1, nullptr, &g_emptyLeaf, 1, g_noFaces, 0, group->m_bbox);
    }
}
