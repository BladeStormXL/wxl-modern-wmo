// SPDX-License-Identifier: GPL-3.0-or-later
// A group's optional data, as its flags ask for them, each found by its tag among the MOGP sub-chunks from the cursor
// to the end of MOGP: light and doodad references, the BSP tree (handed to the client's CAaBsp::Set), vertex colours
// (their alpha fixed by the client unless the root says they are already), the liquid (its type found, its vertices
// made by the client), triangle strips, the second texture coordinates, the extra vertex colours. For a root of a newer
// client, a flag whose chunk the file lacks is cleared and counted, doodads named by FileDataID are left out while that
// setting is off, and a liquid that does not fit its chunk or that the client's tables cannot draw is left out.

#include "native/Natives.hpp"

#include "bind/Counts.hpp"
#include "bind/Features.hpp"
#include "bind/GroupChunks.hpp"
#include "bind/Liquids.hpp"
#include "bind/RootSide.hpp"
#include "building/Buildings.hpp"
#include "draw/Programs.hpp"
#include "draw/Streams.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CAaBsp.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"

#include <cstdint>
#include <cstring>

namespace wxl_modern_wmo::native
{
    namespace
    {
        namespace off = ::wxl::offsets;

        // Group flags (CMapObjGroup::m_flags) and the chunk each asks for.
        constexpr uint32_t kFlagBsp = 0x1;               ///< MOBN, MOBR
        constexpr uint32_t kFlagColors = 0x4;            ///< MOCV
        constexpr uint32_t kFlagLights = 0x200;          ///< MOLR
        constexpr uint32_t kFlagDoodads = 0x800;         ///< MODR
        constexpr uint32_t kFlagLiquid = 0x1000;         ///< MLIQ
        constexpr uint32_t kFlagStrips = 0x20000;        ///< MORI, MORB
        constexpr uint32_t kFlagExtraColors = 0x1000000; ///< a further MOCV
        constexpr uint32_t kFlagSecondUv = 0x2000000;    ///< a second MOTV

        constexpr uint16_t kRootColorsFixed = 0x8;       ///< SMOHeader::m_flags: the vertex colours' alpha left as it is

        // Record sizes.
        constexpr uint32_t kRefSize = 2;       ///< MOLR, MODR, MOBR, MORI
        constexpr uint32_t kNodeSize = 16;     ///< CAaBspNode: MOBN
        constexpr uint32_t kColorSize = 4;     ///< CImVector: MOCV
        constexpr uint32_t kUvSize = 8;        ///< C2Vector: MOTV
        constexpr uint32_t kStripSize = 8;     ///< one batch's strip range in MORB: u32 start, u16 count, padding

        // MLIQ: four u32 (vertices x, y, tiles x, y), the corner (three floats), the material id (u16), then the
        // vertices (8 bytes each) and the tiles (1 byte each).
        constexpr uint32_t kLiquidCornerAt = 16;
        constexpr uint32_t kLiquidMaterialAt = 28;
        constexpr uint32_t kLiquidHeadSize = 30;
        constexpr uint32_t kLiquidVertexSize = 8;

        using SetBspFn = void(__fastcall*)(client::CAaBsp*, void*, client::CAaBspNode*, uint32_t, uint16_t*, uint32_t, const client::CAaBox&);
        using GroupFn = void(__fastcall*)(client::CMapObjGroup*, void*);
        using FindLiquidTypeFn = int32_t(__fastcall*)(client::CMapObjGroup*, void*);
        using GetLiquidTypeFn = int32_t(__fastcall*)(client::CMapObjGroup*, void*, int32_t);
        using AllocVertArrayFn = void(__cdecl*)(client::CMapObjGroup_VertArray**, uint32_t);

        uint32_t g_toldCleared = 0, g_toldDoodads = 0, g_toldLiquids = 0;

        const char* NameOf(const client::CMapObjGroup* self) { return self->m_groupName ? self->m_groupName : ""; }

        /// The sub-chunks from `cursor` to the end of the group file's MOGP; none when the file has no whole MOGP or the
        /// cursor lies outside its data.
        void ChunksFrom(const client::CMapObjGroup* self, client::SIffChunk* cursor, bind::GroupChunks& out)
        {
            out = {};
            auto* file = static_cast<uint8_t*>(self->m_filePtr);
            uint8_t* begin = nullptr;
            uint8_t* end = nullptr;
            if (!file || !bind::MogpData(file, static_cast<uint32_t>(self->m_fileSize), begin, end))
                return;
            const auto at = reinterpret_cast<uintptr_t>(cursor);
            if (at < reinterpret_cast<uintptr_t>(begin) || at > reinterpret_cast<uintptr_t>(end))
                return;
            bind::IndexGroup(reinterpret_cast<uint8_t*>(cursor), end, out);
        }

        int32_t Count(const bind::Slot& slot, uint32_t recordSize) { return static_cast<int32_t>(slot.size / recordSize); }

        uint32_t ReadU32(const uint8_t* p)
        {
            uint32_t v;
            std::memcpy(&v, p, sizeof v);
            return v;
        }

        uint16_t ReadU16(const uint8_t* p)
        {
            uint16_t v;
            std::memcpy(&v, p, sizeof v);
            return v;
        }

        /// What one call reads and changes beside the group.
        struct Pass
        {
            client::CMapObjGroup* self;
            const client::CMapObj* root;
            bind::RootSide* side;

            uint32_t Flags() const { return static_cast<uint32_t>(self->m_flags); }

            /// A flag whose chunk the file lacks: cleared and counted for a newer root's group; kept as it is otherwise.
            void Clear(uint32_t flag, const char* chunk) const
            {
                if (!side)
                    return;
                self->m_flags = static_cast<int32_t>(Flags() & ~flag);
                ++bind::GetCounts().flagsCleared;
                if (bind::LogFew(g_toldCleared))
                    wxl::Log::Info("map objects: {} group {} flags 0x{:X} without {}: cleared", static_cast<const char*>(root->m_wmoName),
                                   NameOf(self), flag, chunk);
            }

            /// A newer root's liquid left out: its type 0, its flag off (its fields as they were written).
            void DropLiquid(const char* why) const
            {
                self->m_liquidType = 0;
                self->m_flags = static_cast<int32_t>(Flags() & ~kFlagLiquid);
                if (bind::LogFew(g_toldLiquids))
                    wxl::Log::Info("map objects: {} group {} liquid left out: {}", static_cast<const char*>(root->m_wmoName), NameOf(self), why);
            }

            void Liquid(const bind::Slot& mliq) const;
        };

        /// Whether MLIQ holds its head, its vertices and its tiles: exact, without wrapping.
        bool LiquidFits(const bind::Slot& mliq)
        {
            if (mliq.size < kLiquidHeadSize)
                return false;
            const uint64_t room = mliq.size - kLiquidHeadSize;
            const uint64_t vertices = uint64_t{ReadU32(mliq.data)} * ReadU32(mliq.data + 4);
            const uint64_t tiles = uint64_t{ReadU32(mliq.data + 8)} * ReadU32(mliq.data + 12);
            return vertices <= room / kLiquidVertexSize && tiles <= room - vertices * kLiquidVertexSize;
        }

        void Pass::Liquid(const bind::Slot& mliq) const
        {
            if (!mliq || (side && !LiquidFits(mliq)))
            {
                if (side)
                {
                    self->m_liquidType = 0;
                    Clear(kFlagLiquid, "MLIQ");
                }
                return;
            }
            const uint8_t* p = mliq.data;
            std::memcpy(&self->m_liquidVerts, p, sizeof self->m_liquidVerts);
            std::memcpy(&self->m_liquidTiles, p + 8, sizeof self->m_liquidTiles);
            std::memcpy(&self->m_liquidCorner, p + kLiquidCornerAt, sizeof self->m_liquidCorner);
            self->m_liquidMaterialId = ReadU16(p + kLiquidMaterialAt);
            const uint32_t vertexCount = static_cast<uint32_t>(self->m_liquidVerts.x) * static_cast<uint32_t>(self->m_liquidVerts.y);
            const uintptr_t vertices = reinterpret_cast<uintptr_t>(p) + kLiquidHeadSize;
            self->m_liquidVertexList = reinterpret_cast<client::SMOLiquidVert*>(vertices);
            self->m_liquidTileList = reinterpret_cast<client::SMOLTile*>(vertices + static_cast<uint32_t>(kLiquidVertexSize * vertexCount));

            if (self->m_liquidType == 0)
            {
                const int32_t found = reinterpret_cast<FindLiquidTypeFn>(off::CMapObjGroup::FindLiquidType)(self, nullptr);
                self->m_liquidType = reinterpret_cast<GetLiquidTypeFn>(off::CMapObjGroup::GetLiquidType_7D7310)(self, nullptr, found);
            }

            if (side)
            {
                if (static_cast<int32_t>(self->m_liquidMaterialId) >= root->m_materialsCount)
                {
                    ++bind::GetCounts().liquidsNoMaterial;
                    DropLiquid("its material is past the root's");
                    return;
                }
                if (!bind::KnownLiquidType(static_cast<uint32_t>(self->m_liquidType)))
                {
                    ++bind::GetCounts().liquidsLeftOut;
                    DropLiquid("its type is not in the client's tables");
                    return;
                }
                ++bind::GetCounts().liquidsKept;
            }
            reinterpret_cast<AllocVertArrayFn>(off::CMapObjGroup::AllocVertArray)(&self->m_liquidVertArray, vertexCount);
            reinterpret_cast<GroupFn>(off::CMapObjGroup::GenLiquidVerts)(self, nullptr);
        }
    }

    void __fastcall CMapObjGroup_CreateOptionalDataPointers(client::CMapObjGroup* self, void* /*edx*/, client::SIffChunk* dataChunk)
    {
        bind::GroupChunks chunks;
        ChunksFrom(self, dataChunk, chunks);
        const Pass pass{self, self->m_parent, bind::SideOf(self->m_parent)};
        const uint32_t entry = pass.Flags();

        if (entry & kFlagLights)
        {
            if (chunks.molr)
            {
                self->m_lightRefList = reinterpret_cast<uint16_t*>(chunks.molr.data);
                self->m_lightRefListCount = Count(chunks.molr, kRefSize);
            }
            else
                pass.Clear(kFlagLights, "MOLR");
        }

        if (entry & kFlagDoodads)
        {
            if (!chunks.modr)
                pass.Clear(kFlagDoodads, "MODR");
            else if (pass.side && pass.side->doodadIds && !bind::g_features.doodads)
            {
                ++bind::GetCounts().doodadsLeftOut;
                if (bind::LogFew(g_toldDoodads))
                    wxl::Log::Info("map objects: {} names its doodads by FileDataID: left out (setting Doodads off)",
                                   static_cast<const char*>(pass.root->m_wmoName));
            }
            else
            {
                self->m_doodadRefList = reinterpret_cast<uint16_t*>(chunks.modr.data);
                self->m_doodadRefListCount = Count(chunks.modr, kRefSize);
            }
        }

        if (entry & kFlagBsp)
        {
            if (chunks.mobn && chunks.mobr)
                reinterpret_cast<SetBspFn>(off::CAaBsp::Set)(&self->m_cAaBspNodePtr1, nullptr, reinterpret_cast<client::CAaBspNode*>(chunks.mobn.data),
                                                            chunks.mobn.size / kNodeSize, reinterpret_cast<uint16_t*>(chunks.mobr.data),
                                                            chunks.mobr.size / kRefSize, self->m_bbox);
            else
                pass.Clear(kFlagBsp, "MOBN");
        }

        if (pass.Flags() & kFlagColors)
        {
            if (chunks.mocvCount)
            {
                self->m_colorVertexList = reinterpret_cast<client::CImVector*>(chunks.mocv[0].data);
                self->m_colorVertexListSize = Count(chunks.mocv[0], kColorSize);
                building::ColoursRead(self, pass.root, chunks.mocv[0].data, chunks.mocv[0].size);
                if (!(pass.root->m_header->m_flags & kRootColorsFixed))
                    reinterpret_cast<GroupFn>(off::CMapObjGroup::FixColorVertexAlpha)(self, nullptr);
            }
            else
                pass.Clear(kFlagColors, "MOCV");
        }

        if (pass.Flags() & kFlagLiquid)
            pass.Liquid(chunks.mliq);

        if (pass.Flags() & kFlagStrips)
        {
            if (chunks.mori && chunks.morb)
            {
                self->m_stripIndices = reinterpret_cast<uint16_t*>(chunks.mori.data);
                self->m_stripIndexCount = Count(chunks.mori, kRefSize);
                self->m_stripBatches = chunks.morb.data;
                if (*reinterpret_cast<const uint8_t*>(off::CMap::s_enableTriangleStrips))
                    for (int32_t i = 0; i < self->m_batchListCount; ++i)
                    {
                        const uint8_t* range = chunks.morb.data + static_cast<uint32_t>(i) * kStripSize;
                        self->m_batchList[i].m_indexStart = ReadU32(range);
                        self->m_batchList[i].m_indexCount = ReadU16(range + 4);
                    }
            }
            else
                pass.Clear(kFlagStrips, "MORI");
        }

        if (pass.Flags() & kFlagSecondUv)
        {
            if (chunks.motvCount >= 2)
            {
                self->m_textureVertexList2 = reinterpret_cast<client::C2Vector*>(chunks.motv[1].data);
                self->m_textureVertexList2Count = Count(chunks.motv[1], kUvSize);
            }
            else
                pass.Clear(kFlagSecondUv, "a second MOTV");
        }

        if (pass.Flags() & kFlagExtraColors)
        {
            const uint32_t which = (pass.Flags() & kFlagColors) ? 1 : 0;
            if (chunks.mocvCount > which)
            {
                self->m_colorVertexListExtra = reinterpret_cast<client::CImVector*>(chunks.mocv[which].data);
                self->m_colorVertexListExtraSize = Count(chunks.mocv[which], kColorSize);
            }
            else
                pass.Clear(kFlagExtraColors, "its extra MOCV");
        }

        if (pass.side && draw::programs::Active())
            draw::streams::Record(self, chunks);
    }
}
