// SPDX-License-Identifier: GPL-3.0-or-later
// A map object group made from its file already in memory: linked to its root's groups, its MOGP header's fields
// copied, its liquid typed, its data pointed at (CMapObjGroup_CreateDataPointers), its batches' materials made and its
// runtime bits set (loaded, attenuation, every batch opaque, the two-layer vertex format). The header of a root of the
// client's own layout is read where the client's files put it; that of a newer root's group, or of a LOD level group,
// is found by its tag, and a group the client cannot read safely is left out (a newer root's: its buffer freed, kept
// loaded and empty; a level's: the reason given to the level store). A level group is made for drawing only: out of
// the root's lists, without BSP, doodads, liquid or occluders.

#include "native/Natives.hpp"

#include "bind/Batches.hpp"
#include "bind/Census.hpp"
#include "bind/Counts.hpp"
#include "bind/EmptyGroup.hpp"
#include "bind/Features.hpp"
#include "bind/GroupChunks.hpp"
#include "bind/LevelBuild.hpp"
#include "bind/Liquids.hpp"
#include "bind/Polys.hpp"
#include "bind/RootSide.hpp"
#include "bind/SplitGroups.hpp"
#include "building/Buildings.hpp"
#include "building/Lamps.hpp"
#include "draw/Retail.hpp"

#include "wxl/Log.hpp"
#include "wxl/formats/WmoFormat.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/S.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace wxl_modern_wmo::native
{
    namespace
    {
        namespace off = ::wxl::offsets;
        namespace wmo = ::wxl::formats::wmo;

        /// Where the client's own files put the MOGP header: after MVER (12 bytes) and MOGP's chunk head (8 bytes).
        constexpr uint32_t kClientHeaderAt = 20;
        constexpr uint32_t kMaxGroups = 512;
        constexpr uint32_t kNoIndex = 0xFFFFFFFF;

        // SMOHeader::m_flags (the root).
        constexpr uint16_t kRootNoAttenuation = 0x1;   ///< no portal attenuation of the vertex colours
        constexpr uint16_t kRootClientLiquids = 0x4;   ///< MOGP's liquid is the client's own type

        // Group flags (MOGP header, CMapObjGroup::m_flags).
        constexpr uint32_t kFlagBsp = 0x1;
        constexpr uint32_t kFlagColors = 0x4;
        constexpr uint32_t kFlagUnreachable = 0x80;
        constexpr uint32_t kFlagDoodads = 0x800;
        constexpr uint32_t kFlagLiquid = 0x1000;
        constexpr uint32_t kFlagInterior = 0x2000;
        constexpr uint32_t kFlagSkybox = 0x40000;
        constexpr uint32_t kFlagOccluders = 0x4000000;
        constexpr uint32_t kLevelDropped = kFlagBsp | kFlagDoodads | kFlagLiquid | kFlagOccluders;

        /// The MOGP liquid value that means none when the root does not give the client's own types.
        constexpr uint32_t kNoLiquid = 15;

        // CMapObjGroup::m_unkLoadedFlag.
        constexpr uint32_t kLoaded = 0x1;
        constexpr uint32_t kAttenuated = 0x2;
        constexpr uint32_t kAllOpaque = 0x4;
        constexpr uint32_t kTwoLayers = 0x8;

        constexpr uint32_t kCompositeShader = 6;

        using GroupFn = void(__fastcall*)(client::CMapObjGroup*, void*);
        using GetLiquidTypeFn = int32_t(__fastcall*)(client::CMapObjGroup*, void*, int32_t);
        using LinkToTailFn = void(__fastcall*)(client::TSList_CMapObjGroup_TSGetExplicitLink_CMapObjGroup*, void*, client::CMapObjGroup*);
        using SMemFreeFn = int32_t(__stdcall*)(void*, const char*, int32_t, uint32_t);
        using SStrCmpFn = int32_t(__stdcall*)(const char*, const char*, uint32_t);

        uint32_t g_toldLeftOut = 0, g_toldLiquid = 0, g_toldMaterials = 0;

        const char* NameOf(const client::CMapObjGroup* self) { return self->m_groupName ? self->m_groupName : ""; }

        /// The groups of the root `self` may stand at: below 512 and below its group count.
        uint32_t SlotsOf(const client::CMapObj* root)
        {
            return root->m_groupInfoCount > 0 ? std::min<uint32_t>(kMaxGroups, static_cast<uint32_t>(root->m_groupInfoCount)) : 0;
        }

        /// The MOGP of a level group or a newer root's group, found by its tag.
        struct TaggedFile
        {
            bool whole = false;
            uint8_t* data = nullptr;   ///< the sub-chunks, right after the header
            bind::GroupChunks chunks;

            const client::SMOGroupHeader* Header() const
            {
                return reinterpret_cast<const client::SMOGroupHeader*>(data - sizeof(client::SMOGroupHeader));
            }
        };

        bool WideFacesRefused(const bind::GroupChunks& c) { return c.mpy2 && !c.mopy && !bind::g_features.widePolys; }

        /// Why a LOD level group cannot be drawn, or null.
        const char* LevelRefusal(const TaggedFile& f, const client::CMapObj* root)
        {
            if (!f.whole)
                return "no whole MOGP";
            const bind::GroupChunks& c = f.chunks;
            if (c.cut)
                return "a sub-chunk past MOGP";
            if (WideFacesRefused(c))
                return "MPY2 polys (WidePolys off)";
            if (c.movx)
                return "32-bit indices (MOVX)";
            if (!c.movi || !c.movt || !c.moba)
                return "no indices, vertices or batches";
            const client::SMOGroupHeader* h = f.Header();
            const int32_t portalEnd = int32_t{h->m_portalStart} + int32_t{h->m_portalCount};
            if (h->m_portalCount && portalEnd > root->m_portalRefCount)
                return "a portal range past the root's";
            if ((h->m_flags & kFlagInterior) && !((h->m_flags & kFlagColors) && c.mocvCount))
                return "interior without vertex colours";
            return nullptr;
        }

        /// Why a newer root's group is left out (its counter raised), or null.
        const char* SideRefusal(const TaggedFile& f)
        {
            bind::Counts& counts = bind::GetCounts();
            const bind::GroupChunks& c = f.chunks;
            if (!f.whole || c.cut)
            {
                ++counts.cutGroups;
                return "no whole MOGP, or a sub-chunk past it";
            }
            if (WideFacesRefused(c))
            {
                ++counts.widePolys;
                return "MPY2 polys (WidePolys off)";
            }
            if (c.movx && !c.movi)
            {
                ++counts.wideIndices;
                return "32-bit indices (MOVX)";
            }
            if (!c.mobn || !c.mobr)
            {
                ++counts.noBsp;
                return "no BSP tree (MOBN, MOBR)";
            }
            return nullptr;
        }

        /// A newer root's group left out: marked refused at each place of the root it stands at, its buffer given back
        /// to the client, kept loaded and empty.
        void LeaveOut(client::CMapObjGroup* self, client::CMapObj* root, bind::RootSide* side, const char* why)
        {
            uint32_t index = kNoIndex;
            for (uint32_t i = 0, n = SlotsOf(root); i < n; ++i)
                if (root->m_mapObjGroupArray[i] == self)
                {
                    side->Refuse(i);
                    index = i;
                }
            if (bind::LogFew(g_toldLeftOut))
                wxl::Log::Info("map objects: a group of {} left out: {}", static_cast<const char*>(root->m_wmoName), why);
            reinterpret_cast<SMemFreeFn>(off::SMemFree)(self->m_filePtr, ".\\MapObjRead.cpp", 0, 0);
            self->m_filePtr = nullptr;
            self->m_fileSize = 0;
            bind::MakeEmptyGroup(self, root, index);
        }

        /// The split parent of a newer root's group, kept beside the root at the group's first place.
        void NoteSplitParent(const client::CMapObjGroup* self, const client::CMapObj* root, bind::RootSide* side,
                             const client::SMOGroupHeader* header)
        {
            const uint32_t n = SlotsOf(root);
            for (uint32_t i = 0; i < n; ++i)
                if (root->m_mapObjGroupArray[i] == self)
                {
                    const uint16_t parentPlus1 = bind::split::ParentPlus1(header->unused_003C, header->unused_0040, n);
                    side->splitParentPlus1[i] = parentPlus1;
                    if (parentPlus1)
                        side->split = true;
                    return;
                }
        }

        /// A root's material by index, read where the client reads it (an index past the list included).
        const client::SMOMaterial& MaterialAt(const client::CMapObj* root, uint32_t index)
        {
            const uintptr_t at = reinterpret_cast<uintptr_t>(root->m_materialList) + index * sizeof(client::SMOMaterial);
            return *reinterpret_cast<const client::SMOMaterial*>(at);
        }

        /// The group's type of liquid from its MOGP value, through the client's own table.
        void TypeLiquid(client::CMapObjGroup* self, const client::CMapObj* root, bind::RootSide* side, uint32_t value)
        {
            uint32_t type = value;
            if (!(root->m_header->m_flags & kRootClientLiquids))
                type = value == kNoLiquid ? 0 : value + 1;
            self->m_liquidType =
                reinterpret_cast<GetLiquidTypeFn>(off::CMapObjGroup::GetLiquidType_7D7310)(self, nullptr, static_cast<int32_t>(type));
            if (side && self->m_liquidType && !bind::KnownLiquidType(static_cast<uint32_t>(self->m_liquidType)))
            {
                ++bind::GetCounts().liquidsLeftOut;
                if (bind::LogFew(g_toldLiquid))
                    wxl::Log::Info("map objects: {} group {} liquid type {} is not in the client's tables: left out",
                                   static_cast<const char*>(root->m_wmoName), NameOf(self), self->m_liquidType);
                self->m_liquidType = 0;
            }
        }

        /// A newer root's batches: those reading their material by the wide id, those naming one past the root's.
        void CountBatches(const client::CMapObjGroup* self, const client::CMapObj* root)
        {
            bind::Counts& counts = bind::GetCounts();
            uint32_t past = 0;
            for (int32_t i = 0; i < self->m_batchListCount; ++i)
            {
                const client::SMOBatch& batch = self->m_batchList[i];
                if (batch.m_flags & wmo::kBatchFlagWideMaterial)
                    ++counts.wideBatches;
                if (!(bind::MaterialOf(batch) < static_cast<uint32_t>(root->m_materialsCount)))
                    ++past;
            }
            if (!past)
                return;
            counts.batchesPastMaterials += past;
            if (bind::LogFew(g_toldMaterials))
                wxl::Log::Info("map objects: {} group {}: {} batches name a material past the root's {}",
                               static_cast<const char*>(root->m_wmoName), NameOf(self), past, root->m_materialsCount);
        }

        /// The range of indices and vertices the opaque batches before the first blended one cover, the bit that says
        /// every batch is opaque, and the bit of the two-layer vertex format when a batch's material reads two layers.
        void ScanBatches(client::CMapObjGroup* self, const client::CMapObj* root)
        {
            uint32_t indexMin = 0xFFFFFFFF, indexMax = 0;
            uint16_t vertexMin = 0xFFFF, vertexMax = 0;
            for (int32_t i = 0; i < self->m_batchListCount; ++i)
            {
                const client::SMOBatch& batch = self->m_batchList[i];
                if (MaterialAt(root, bind::BatchMaterial(batch, root)).m_blendMode)
                {
                    self->m_unkLoadedFlag &= ~kAllOpaque;
                    break;
                }
                const uint16_t vertexStart = batch.m_vertexStart, vertexEnd = batch.m_vertexEnd;
                const uint32_t indexStart = batch.m_indexStart;
                const uint32_t indexLast = indexStart + batch.m_indexCount - 1u;   // wraps at 32 bits
                vertexMax = std::max(vertexMax, vertexEnd);
                vertexMin = std::min(vertexMin, vertexStart);
                indexMin = std::min(indexMin, indexStart);
                indexMax = std::max(indexMax, indexLast);
            }
            self->m_indexMin = indexMin;
            self->m_indexMax = indexMax;
            self->m_vertexMin = vertexMin;
            self->m_vertexMax = vertexMax;
            for (int32_t i = 0; i < self->m_batchListCount; ++i)
            {
                const uint32_t material = bind::BatchMaterial(self->m_batchList[i], root);
                if (MaterialAt(root, material).m_shader == kCompositeShader || draw::ReadsTwoLayers(root, material))
                {
                    self->m_unkLoadedFlag |= kTwoLayers;
                    break;
                }
            }
        }
    }

    void __fastcall CMapObjGroup_Create(client::CMapObjGroup* self, void* /*edx*/)
    {
        client::CMapObj* root = self->m_parent;
        bind::RootSide* side = bind::SideOf(root);
        const bool level = bind::g_levelBuild.active;
        building::GroupBegins(self);
        auto* file = static_cast<uint8_t*>(self->m_filePtr);

        // The header and where the sub-chunks begin.
        const client::SMOGroupHeader* header = nullptr;
        uint8_t* data = nullptr;
        if (!side && !level)
        {
            header = reinterpret_cast<const client::SMOGroupHeader*>(file + kClientHeaderAt);
            data = file + kClientHeaderAt + sizeof(client::SMOGroupHeader);
        }
        else
        {
            TaggedFile tagged;
            uint8_t* end = nullptr;
            tagged.whole = file && bind::MogpData(file, static_cast<uint32_t>(self->m_fileSize), tagged.data, end);
            if (tagged.whole)
                bind::IndexGroup(tagged.data, end, tagged.chunks);
            if (level)
            {
                if (const char* why = LevelRefusal(tagged, root))
                {
                    bind::g_levelBuild.refusal = why;
                    return;
                }
            }
            else
            {
                if (const char* why = SideRefusal(tagged))
                {
                    LeaveOut(self, root, side, why);
                    return;
                }
                ++bind::GetCounts().groups;
            }
            header = tagged.Header();
            data = tagged.data;
        }

        // The header's fields.
        if (!level)
            reinterpret_cast<LinkToTailFn>(
                off::TSList_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH_TSGetExplicitLink_DBCache_GuildStats_C_int_HASHKEY_INT_DBCACHEHASH::LinkToTail)(
                &root->m_mapObjGroupList, nullptr, self);
        self->m_groupName = reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(root->m_groupNameList) + header->m_groupName);
        uint32_t flags = header->m_flags;
        if (!root->m_skybox)
            flags &= ~kFlagSkybox;
        self->m_flags = static_cast<int32_t>(flags);
        std::memcpy(&self->m_bbox, &header->m_boundingBox, sizeof self->m_bbox);
        self->m_portalStart = header->m_portalStart;
        self->m_portalCount = header->m_portalCount;
        self->m_transparencyBatchesCount = header->m_transBatchCount;
        self->m_intBatchCount = header->m_intBatchCount;
        self->m_extBatchCount = header->m_extBatchCount;
        std::memcpy(self->m_fogs, header->m_fogIds, sizeof self->m_fogs);
        self->m_wmoGroupId = static_cast<int32_t>(header->m_uniqueID);
        if (side && !level)
            NoteSplitParent(self, root, side, header);

        // The liquid; a level group has none, nor BSP, doodads or occluders.
        TypeLiquid(self, root, side, header->m_groupLiquid);
        if (level)
        {
            self->m_liquidType = 0;
            self->m_flags = static_cast<int32_t>(static_cast<uint32_t>(self->m_flags) & ~kLevelDropped);
        }

        CMapObjGroup_CreateDataPointers(self, nullptr, reinterpret_cast<client::SIffChunk*>(data));

        if (side)
        {
            if (bind::PolySize(self) == wmo::kWidePolySize)
                ++bind::GetCounts().widePolyGroups;
            // An unreachable group's batches are not drawn.
            if ((static_cast<uint32_t>(self->m_flags) & kFlagUnreachable) && self->m_batchListCount)
            {
                self->m_batchListCount = 0;
                self->m_transparencyBatchesCount = self->m_intBatchCount = self->m_extBatchCount = 0;
            }
        }

        for (int32_t i = 0; i < self->m_batchListCount; ++i)
            CMapObj_CreateMaterial(root, nullptr, bind::BatchMaterial(self->m_batchList[i], root));

        self->m_unkLoadedFlag |= kLoaded;
        if ((root->m_header->m_flags & kRootNoAttenuation) || (side && !self->m_colorVertexList))
            self->m_unkLoadedFlag |= kAttenuated;
        else
            self->m_unkLoadedFlag &= ~kAttenuated;

        if (side)
            CountBatches(self, root);

        if (!level && reinterpret_cast<SStrCmpFn>(off::SStrCmp)(self->m_groupName, "antiportal", 0x7FFFFFFF) == 0)
            reinterpret_cast<GroupFn>(off::CMapObjGroup::HandleAntiportal)(self, nullptr);

        self->m_unkLoadedFlag |= kAllOpaque;
        if (self->m_batchListCount > 0)
            ScanBatches(self, root);
        bind::census::GroupMade(self, root, level);
        building::GroupMade(self, root);
        building::lamps::GroupMade(self, root);
    }
}
