// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::Create: a newer group's header found by tag, the group left out (kept loaded and empty) when the
// client could not read it safely (wide indices, no BSP, cut short), its liquid typed by the client's tables, each
// batch's material by its wide id, no portal attenuation without vertex colours, an unreachable group's batches not drawn;
// a LOD level's group made render only (bind/LevelBuild), out of the root's lists; a group read by our programs of a
// newer shader carries the client's two-layer vertices.

// baseline: gen/CMapObjGroup_Create.gen.cpp 0xeaae801f6094b187

#include "gen/Types.gen.hpp"
#include "bind/Counts.hpp"
#include "bind/EmptyGroup.hpp"
#include "bind/Polys.hpp"
#include "bind/GroupChunks.hpp"
#include "bind/Liquids.hpp"
#include "bind/RootSide.hpp"
#include "bind/SplitGroups.hpp"
#include "bind/Batches.hpp"
#include "bind/LevelBuild.hpp"
#include "native/Natives.hpp"
#include "bind/Features.hpp"
#include "draw/Retail.hpp"

#include "wxl/Log.hpp"

#include <algorithm>
#include <new>
#include <typeinfo>
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/S.hpp"

#ifndef STORM_MAX_STR
#define STORM_MAX_STR 0x7FFFFFFF
#endif

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup_LinkToTail = reinterpret_cast<void(__fastcall*)(TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup*, void*, CMapObjGroup *)>(::wxl::offsets::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail);
            inline const auto CMapObjGroup_GetLiquidType = reinterpret_cast<int32_t(__fastcall*)(CMapObjGroup*, void*, uint32_t)>(::wxl::offsets::CMapObjGroup::GetLiquidType_7D7310);
            inline const auto SStrCmp = reinterpret_cast<int32_t(__stdcall*)(const char *, const char *, size_t)>(::wxl::offsets::SStrCmp);
            inline const auto CMapObjGroup_HandleAntiportal = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::HandleAntiportal);
            inline const auto SMemFree = reinterpret_cast<::wxl::offsets::SMemFreeFn>(::wxl::offsets::SMemFree);
        }

        uint32_t g_toldRefused = 0, g_toldBatches = 0, g_toldLiquid = 0;

        /// Why the client cannot read a newer group safely yet, or null.
        /// Why a LOD level's file cannot be drawn in place of its base group, or null: its own chunks, its indices, and
        /// its portal range inside the root's (the attenuation reads the root's portals through it).
        const char* LevelRefusal(CMapObjGroup* self, uint8_t*& begin)
        {
            uint8_t* end;
            if (!bind::MogpData(static_cast<uint8_t*>(self->m_filePtr), static_cast<uint32_t>(self->m_fileSize), begin, end))
                return "no whole MOGP";
            bind::GroupChunks g;
            bind::IndexGroup(begin, end, g);
            if (g.cut)
                return "a sub-chunk past MOGP";
            if (g.mpy2 && !g.mopy && !bind::g_features.widePolys)
                return "MPY2 polys (WidePolys off)";
            if (g.movx)
                return "32-bit indices (MOVX)";
            if (!g.movi || !g.movt || !g.moba)
                return "no indices, vertices or batches";
            const SMOGroupHeader* header = reinterpret_cast<const SMOGroupHeader*>(begin) - 1;
            // An empty range reads nothing, wherever it starts (retail files leave the start of an empty one anywhere).
            if (header->m_portalCount &&
                uint32_t{header->m_portalStart} + header->m_portalCount > static_cast<uint32_t>(self->m_parent->m_portalRefCount))
                return "a portal range past the root's";
            // An interior is lit by its vertex colours alone: without them it draws black.
            if ((header->m_flags & 0x2000) && !((header->m_flags & 0x4) && g.mocvCount))
                return "interior without vertex colours";
            return nullptr;
        }

        const char* Refusal(CMapObjGroup* self, uint8_t*& begin)
        {
            uint8_t* end;
            if (!bind::MogpData(static_cast<uint8_t*>(self->m_filePtr), static_cast<uint32_t>(self->m_fileSize), begin, end))
                return ++bind::GetCounts().cutGroups, "no whole MOGP";
            bind::GroupChunks g;
            bind::IndexGroup(begin, end, g);
            if (g.cut)
                return ++bind::GetCounts().cutGroups, "a sub-chunk past MOGP";
            if (g.mpy2 && !g.mopy && !bind::g_features.widePolys)
                return ++bind::GetCounts().widePolys, "MPY2 polys";
            if (g.movx && !g.movi)
                return ++bind::GetCounts().wideIndices, "MOVX indices";
            if (!g.mobn || !g.mobr)
                return ++bind::GetCounts().noBsp, "no BSP tree";
            return nullptr;
        }

        /// A group the client cannot read: its buffer freed, never asked again, kept loaded and empty (no loading
        /// barrier stands around it).
        void Refuse(CMapObjGroup* self, bind::RootSide& side, const char* why)
        {
            CMapObj* parent = self->m_parent;
            uint32_t index = 0xFFFFFFFFu;
            for (uint32_t i = 0; i < 512 && i < static_cast<uint32_t>(parent->m_groupInfoCount); i++)
                if (parent->m_mapObjGroupArray[i] == self)
                    side.Refuse(i), index = i;
            if (bind::LogFew(g_toldRefused))
                wxl::Log::Info("map objects: a group of {} left out: {}", parent->m_wmoName, why);
            stock::SMemFree(self->m_filePtr, ".\\MapObjRead.cpp", 0, 0);
            self->m_filePtr = nullptr;
            self->m_fileSize = 0;
            bind::MakeEmptyGroup(self, parent, index);
        }
    }

    // CMapObjGroup::GetLiquidType, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl CMapObjGroup_GetLiquidType(CMapObjGroup* self, uint32_t groupLiquid)
    {
        if (groupLiquid < 21 && groupLiquid) {
            switch ((groupLiquid - 1) & 3) {
                case 0:
                    return (self->m_flags & 0x80000) ? 14 : 13;

                case 1:
                    return 14;

                case 2:
                    return 19;

                case 3:
                    return 20;
            }
        }

        return groupLiquid;
    }

    // CMapObjGroup::Create (wxl::offsets::CMapObjGroup::Create, thiscall).
    void __fastcall CMapObjGroup_Create(CMapObjGroup* self, void* /* edx */)
    {
        SMOGroupHeader* header = reinterpret_cast<SMOGroupHeader*>(static_cast<uint8_t*>(self->m_filePtr) + 20);
        bind::RootSide* side = bind::SideOf(self->m_parent);
        // A LOD level's group: render only, never in the root's lists (no BSP, liquid, doodads or occluders).
        const bool level = bind::g_levelBuild.active;
        if (level) {
            uint8_t* data;
            if (const char* why = LevelRefusal(self, data)) {
                bind::g_levelBuild.refusal = why;
                return;
            }
            header = reinterpret_cast<SMOGroupHeader*>(data) - 1;
        } else if (side) {
            uint8_t* data;
            if (const char* why = Refusal(self, data)) {
                Refuse(self, *side, why);
                return;
            }
            header = reinterpret_cast<SMOGroupHeader*>(data) - 1;
            ++bind::GetCounts().groups;
        }
        if (!level)
            stock::TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup_LinkToTail(&(self->m_parent->m_mapObjGroupList), nullptr, self);

        CMapObj* parent = self->m_parent;
        self->m_groupName = &parent->m_groupNameList[header->m_groupName];
        self->m_flags = header->m_flags;

        if (!parent->m_skybox) {
            self->m_flags &= ~0x40000;
        }

        self->m_bbox = header->m_boundingBox;
        self->m_portalStart = header->m_portalStart;
        self->m_portalCount = header->m_portalCount;
        // A split child's parent (flags2 at 0x3C, the parent's index at 0x40): kept for the portal traversal.
        if (side && !level) {
            const uint32_t count = std::min<uint32_t>(512u, static_cast<uint32_t>(parent->m_groupInfoCount));
            for (uint32_t i = 0; i < count; ++i) {
                if (parent->m_mapObjGroupArray[i] != self)
                    continue;
                side->splitParentPlus1[i] = bind::split::ParentPlus1(header->unused_003C, header->unused_0040, count);
                side->split |= side->splitParentPlus1[i] != 0;
                break;
            }
        }
        self->m_transparencyBatchesCount = header->m_transBatchCount;
        self->m_intBatchCount = header->m_intBatchCount;
        self->m_extBatchCount = header->m_extBatchCount;
        memcpy(self->m_fogs, header->m_fogIds, sizeof(self->m_fogs));
        self->m_wmoGroupId = header->m_uniqueID;

        if (parent->m_header->m_flags & 0x4) {
            self->m_liquidType = stock::CMapObjGroup_GetLiquidType(self, nullptr, header->m_groupLiquid);
        } else {
            self->m_liquidType = CMapObjGroup_GetLiquidType(self, header->m_groupLiquid == 15 ? 0 : header->m_groupLiquid + 1);
        }

        if (side && self->m_liquidType && !bind::KnownLiquidType(static_cast<uint32_t>(self->m_liquidType))) {
            ++bind::GetCounts().liquidsLeftOut;
            if (bind::LogFew(g_toldLiquid))
                wxl::Log::Info("map objects: {} group liquid type {} is not in the client's tables: left out",
                               parent->m_wmoName, self->m_liquidType);
            self->m_liquidType = 0;
        }

        if (level) {
            self->m_liquidType = 0;
            self->m_flags &= ~(0x1 | 0x800 | 0x1000 | 0x4000000);
        }

        CMapObjGroup_CreateDataPointers(self, nullptr, reinterpret_cast<SIffChunk*>(header + 1));

        if (side) {
            bind::GetCounts().widePolyGroups += bind::PolySize(self) == wxl::formats::wmo::kWidePolySize;
            // Unreachable (0x80): built and queried as the client queries such a group, its batches not drawn.
            if ((self->m_flags & 0x80) && self->m_batchListCount) {
                self->m_batchListCount = 0;
                self->m_transparencyBatchesCount = self->m_intBatchCount = self->m_extBatchCount = 0;
            }
        }

        CMapObj* mapObj = self->m_parent;

        for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_batchListCount); i++) {
            CMapObj_CreateMaterialAt(mapObj, nullptr, bind::BatchMaterial(self->m_batchList[i], mapObj));
        }

        self->m_unkLoadedFlag = (self->m_unkLoadedFlag & ~0x2) | 0x1;

        if (mapObj->m_header->m_flags & 0x1) {
            self->m_unkLoadedFlag |= 0x2;
        }

        // A newer group without vertex colours: nothing to attenuate at its portals (the client writes colours there).
        if (side && !self->m_colorVertexList) {
            self->m_unkLoadedFlag |= 0x2;
        }

        // A newer batch naming a material its root lacks reads the root's first (counted, the first few logged).
        if (side) {
            uint32_t past = 0;
            for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_batchListCount); i++) {
                const bool wide = (self->m_batchList[i].m_flags & wxl::formats::wmo::kBatchFlagWideMaterial) != 0;
                bind::GetCounts().wideBatches += wide;
                past += wide && bind::MaterialOf(self->m_batchList[i]) >= static_cast<uint32_t>(mapObj->m_materialsCount);
            }
            if (past) {
                bind::GetCounts().batchesPastMaterials += past;
                if (bind::LogFew(g_toldBatches))
                    wxl::Log::Info("map objects: {} group {}: {} batches name a material past the root's {}", mapObj->m_wmoName,
                                   self->m_groupName, past, mapObj->m_materialsCount);
            }
        }

        if (!level && !stock::SStrCmp(self->m_groupName, "antiportal", STORM_MAX_STR)) {
            stock::CMapObjGroup_HandleAntiportal(self, nullptr);
        }

        self->m_unkLoadedFlag |= 0x4;

        uint32_t batchCount = self->m_batchListCount;

        if (!batchCount) {
            return;
        }

        self->m_indexMin = 0xFFFFFFFF;
        self->m_indexMax = 0;
        self->m_vertexMin = 0xFFFF;
        self->m_vertexMax = 0;

        for (uint32_t i = 0; i < batchCount; i++) {
            SMOBatch& batch = self->m_batchList[i];

            if (mapObj->m_materialList[bind::BatchMaterial(batch, mapObj)].m_blendMode) {
                self->m_unkLoadedFlag &= ~0x4;
                break;
            }

            uint32_t indexEnd = batch.m_indexCount + batch.m_indexStart - 1;

            if (self->m_vertexMax < batch.m_vertexEnd) {
                self->m_vertexMax = batch.m_vertexEnd;
            }

            if (self->m_vertexMin > batch.m_vertexStart) {
                self->m_vertexMin = batch.m_vertexStart;
            }

            if (self->m_indexMin > batch.m_indexStart) {
                self->m_indexMin = batch.m_indexStart;
            }

            if (self->m_indexMax < indexEnd) {
                self->m_indexMax = indexEnd;
            }
        }

        for (uint32_t i = 0; i < batchCount; i++) {
            const uint32_t material = bind::BatchMaterial(self->m_batchList[i], mapObj);
            // The composite, and the newer materials our programs draw with a second colour or coordinates.
            if (mapObj->m_materialList[material].m_shader == 6 || draw::ReadsTwoLayers(mapObj, material)) {
                self->m_unkLoadedFlag |= 0x8;
                return;
            }
        }
    }
}
