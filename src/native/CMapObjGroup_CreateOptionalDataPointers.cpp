// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::CreateOptionalDataPointers by tag. A newer group's flag without its chunk is cleared in the client's
// field (as the client clears the skybox flag), its doodads named by FileDataID placed by CreateRefs, its liquid (MLIQ) read
// in place, left out when the client's tables cannot type it or it names a material its root lacks.

// baseline: gen/CMapObjGroup_CreateOptionalDataPointers.gen.cpp 0x87e16cb53876665d

#include "gen/Types.gen.hpp"
#include "bind/Counts.hpp"
#include "bind/GroupChunks.hpp"
#include "bind/Liquids.hpp"
#include "bind/RootSide.hpp"
#include "draw/Programs.hpp"
#include "draw/Streams.hpp"
#include "native/Natives.hpp"
#include "bind/Features.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CAaBsp.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CAaBsp_Set = reinterpret_cast<void(__fastcall*)(CAaBsp*, void*, CAaBspNode *, uint32_t, uint16_t *, uint32_t, const CAaBox &)>(::wxl::offsets::CAaBsp::Set);
            inline const auto CMapObjGroup_FixColorVertexAlpha = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::FixColorVertexAlpha);
            inline const auto CMapObjGroup_GetLiquidType = reinterpret_cast<int32_t(__fastcall*)(CMapObjGroup*, void*, uint32_t)>(::wxl::offsets::CMapObjGroup::GetLiquidType_7D7310);
            inline const auto CMapObjGroup_FindLiquidType = reinterpret_cast<int32_t(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::FindLiquidType);
            inline const auto CMapObjGroup_AllocVertArray = reinterpret_cast<void(__cdecl*)(CMapObjGroup_VertArray **, uint32_t)>(::wxl::offsets::CMapObjGroup::AllocVertArray);
            inline const auto CMapObjGroup_GenLiquidVerts = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*)>(::wxl::offsets::CMapObjGroup::GenLiquidVerts);
            inline auto& CMap_s_enableTriangleStrips = *reinterpret_cast<bool*>(::wxl::offsets::CMap::s_enableTriangleStrips);
        }

        uint32_t g_toldFlags = 0, g_toldLiquid = 0, g_toldDoodads = 0;

        /// A newer group's flag whose chunk the file lacks: cleared in the client's field, counted, first few logged.
        void ClearFlag(CMapObjGroup* self, uint32_t flag, const char* chunk)
        {
            self->m_flags &= ~static_cast<int32_t>(flag);
            ++bind::GetCounts().flagsCleared;
            if (bind::LogFew(g_toldFlags))
                wxl::Log::Info("map objects: {} group {} flags 0x{:X} without {}: cleared", self->m_parent->m_wmoName,
                               self->m_groupName, flag, chunk);
        }

        /// Whether a liquid's header and data fit its chunk.
        bool LiquidFits(const bind::Slot& mliq)
        {
            if (mliq.size < 30)
                return false;
            const auto* h = reinterpret_cast<const uint32_t*>(mliq.data);
            const uint64_t need = 30 + 8ull * h[0] * h[1] + uint64_t{h[2]} * h[3];
            return need <= mliq.size;
        }
    }

    // CMapObjGroup::CreateOptionalDataPointers (wxl::offsets::CMapObjGroup::CreateOptionalDataPointers, thiscall).
    void __fastcall CMapObjGroup_CreateOptionalDataPointers(CMapObjGroup* self, void* /* edx */, SIffChunk * dataChunk)
    {
        uint8_t* begin = reinterpret_cast<uint8_t*>(dataChunk);
        uint8_t* end = begin;
        uint8_t* data;
        if (bind::MogpData(static_cast<uint8_t*>(self->m_filePtr), static_cast<uint32_t>(self->m_fileSize), data, end) &&
            (begin < data || begin > end))
            end = begin;
        bind::GroupChunks g;
        bind::IndexGroup(begin, end, g);
        const bind::RootSide* side = bind::SideOf(self->m_parent);
        uint32_t flags = self->m_flags;

        if (flags & 0x200) {
            if (g.molr) {
                self->m_lightRefList = reinterpret_cast<uint16_t*>(g.molr.data);
                self->m_lightRefListCount = g.molr.size >> 1;
            } else if (side) {
                ClearFlag(self, 0x200, "MOLR");
            }
        }

        if (flags & 0x800) {
            if (g.modr && !(side && side->doodadIds && !bind::g_features.doodads)) {
                self->m_doodadRefList = reinterpret_cast<uint16_t*>(g.modr.data);
                self->m_doodadRefListCount = g.modr.size >> 1;
            } else if (side && g.modr) {
                ++bind::GetCounts().doodadsLeftOut;
                if (bind::LogFew(g_toldDoodads))
                    wxl::Log::Info("map objects: {} names its doodads by FileDataID: left out (setting Doodads off)",
                                   self->m_parent->m_wmoName);
            } else if (side) {
                ClearFlag(self, 0x800, "MODR");
            }
        }

        if (flags & 0x1) {
            if (g.mobn && g.mobr) {
                stock::CAaBsp_Set(&(self->m_cAaBspNodePtr1), nullptr, reinterpret_cast<CAaBspNode*>(g.mobn.data),
                                  g.mobn.size >> 4, reinterpret_cast<uint16_t*>(g.mobr.data), g.mobr.size >> 1, self->m_bbox);
            } else if (side) {
                ClearFlag(self, 0x1, "MOBN");
            }
        }

        if (self->m_flags & 0x4) {
            if (g.mocvCount) {
                CMapObj* parent = self->m_parent;
                self->m_colorVertexList = reinterpret_cast<CImVector*>(g.mocv[0].data);
                self->m_colorVertexListSize = g.mocv[0].size >> 2;

                if (!(parent->m_header->m_flags & 0x8)) {
                    stock::CMapObjGroup_FixColorVertexAlpha(self, nullptr);
                }
            } else if (side) {
                ClearFlag(self, 0x4, "MOCV");
            }
        }

        if (self->m_flags & 0x1000) {
            if (g.mliq && (!side || LiquidFits(g.mliq))) {
                uint32_t* header = reinterpret_cast<uint32_t*>(g.mliq.data);
                self->m_liquidVerts.x = header[0];
                self->m_liquidVerts.y = header[1];
                self->m_liquidTiles.x = header[2];
                self->m_liquidTiles.y = header[3];
                self->m_liquidCorner = *reinterpret_cast<C3Vector*>(&header[4]);

                uint16_t materialId = *reinterpret_cast<uint16_t*>(&header[7]);
                uint8_t* liquid = reinterpret_cast<uint8_t*>(&header[7]) + 2;
                self->m_liquidVertexList = reinterpret_cast<SMOLiquidVert*>(liquid);
                liquid += 8 * self->m_liquidVerts.x * self->m_liquidVerts.y;
                self->m_liquidTileList = reinterpret_cast<SMOLTile*>(liquid);
                self->m_liquidMaterialId = materialId;

                if (!self->m_liquidType) {
                    self->m_liquidType = stock::CMapObjGroup_GetLiquidType(self, nullptr, stock::CMapObjGroup_FindLiquidType(self, nullptr));
                }

                // A newer liquid is left out when it names a material its root lacks (the client's liquid geometry stops
                // the game on one).
                const bool noMaterial = side && materialId >= static_cast<uint32_t>(self->m_parent->m_materialsCount);
                if (noMaterial) {
                    ++bind::GetCounts().liquidsNoMaterial;
                    if (bind::LogFew(g_toldLiquid))
                        wxl::Log::Info("map objects: {} group {} liquid material {} is past its root's {}: left out",
                                       self->m_parent->m_wmoName, self->m_groupName, materialId, self->m_parent->m_materialsCount);
                    self->m_liquidType = 0;
                    self->m_flags &= ~0x1000;
                } else if (side && !bind::KnownLiquidType(static_cast<uint32_t>(self->m_liquidType))) {
                    ++bind::GetCounts().liquidsLeftOut;
                    if (bind::LogFew(g_toldLiquid))
                        wxl::Log::Info("map objects: {} group {} liquid type {} is not in the client's tables: left out",
                                       self->m_parent->m_wmoName, self->m_groupName, self->m_liquidType);
                    self->m_liquidType = 0;
                    self->m_flags &= ~0x1000;
                } else {
                    bind::GetCounts().liquidsKept += side != nullptr;
                    stock::CMapObjGroup_AllocVertArray(&self->m_liquidVertArray, self->m_liquidVerts.x * self->m_liquidVerts.y);
                    stock::CMapObjGroup_GenLiquidVerts(self, nullptr);
                }
            } else if (side) {
                self->m_liquidType = 0;
                ClearFlag(self, 0x1000, "MLIQ");
            }
        }

        if (self->m_flags & 0x20000) {
            if (g.mori && g.morb) {
                self->m_stripIndices = reinterpret_cast<uint16_t*>(g.mori.data);
                self->m_stripIndexCount = g.mori.size >> 1;
                self->m_stripBatches = g.morb.data;

                if (stock::CMap_s_enableTriangleStrips) {
                    for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_batchListCount); i++) {
                        self->m_batchList[i].m_indexStart = *reinterpret_cast<uint32_t*>(&self->m_stripBatches[8 * i]);
                        self->m_batchList[i].m_indexCount = *reinterpret_cast<uint16_t*>(&self->m_stripBatches[8 * i + 4]);
                    }
                }
            } else if (side) {
                ClearFlag(self, 0x20000, "MORI");
            }
        }

        flags = self->m_flags;

        if (flags & 0x2000000) {
            if (g.motvCount > 1) {
                self->m_textureVertexList2 = reinterpret_cast<C2Vector*>(g.motv[1].data);
                self->m_textureVertexList2Count = g.motv[1].size >> 3;
            } else if (side) {
                ClearFlag(self, 0x2000000, "a second MOTV");
            }
        }

        // The extra colours: the second MOCV, or the only one of a group without the first's flag.
        const uint32_t extra = (flags & 0x4) ? 1 : 0;
        if (flags & 0x1000000) {
            if (g.mocvCount > extra) {
                self->m_colorVertexListExtra = reinterpret_cast<CImVector*>(g.mocv[extra].data);
                self->m_colorVertexListExtraSize = g.mocv[extra].size >> 2;
            } else if (side) {
                ClearFlag(self, 0x1000000, "its extra MOCV");
            }
        }

        // MOTV 3, MOTV 4 and MOC2, read in place by our programs of the newer shaders as a second vertex stream.
        if (side && draw::programs::Active())
            draw::streams::Record(self, g);
    }
}
