// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::CreateOptionalDataPointers. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CAaBsp.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"

namespace wxl_modern_wmo::gen
{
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
    }

    // CMapObjGroup::CreateOptionalDataPointers, Wow.exe 0x007D7C30 (thiscall).
    void __fastcall CMapObjGroup_CreateOptionalDataPointers(CMapObjGroup* self, void* /* edx */, SIffChunk * dataChunk)
    {
        SIffChunk* chunk = dataChunk;
        uint32_t flags = self->m_flags;

        if (flags & 0x200) {
            self->m_lightRefList = reinterpret_cast<uint16_t*>(&chunk->m_data);
            self->m_lightRefListCount = chunk->m_size >> 1;
            chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        }

        if (flags & 0x800) {
            self->m_doodadRefList = reinterpret_cast<uint16_t*>(&chunk->m_data);
            self->m_doodadRefListCount = chunk->m_size >> 1;
            chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        }

        if (flags & 0x1) {
            uint32_t nodeSize = chunk->m_size;
            CAaBspNode* nodes = reinterpret_cast<CAaBspNode*>(&chunk->m_data);
            chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + nodeSize);
            uint32_t faceSize = chunk->m_size;
            uint16_t* faces = reinterpret_cast<uint16_t*>(&chunk->m_data);
            chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + faceSize);
            stock::CAaBsp_Set(&(self->m_cAaBspNodePtr1), nullptr, nodes, nodeSize >> 4, faces, faceSize >> 1, self->m_bbox);
        }

        if (self->m_flags & 0x400) {
            for (uint32_t i = 0; i < 4; i++) {
                chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
            }
        }

        if (self->m_flags & 0x4) {
            CMapObj* parent = self->m_parent;
            self->m_colorVertexList = reinterpret_cast<CImVector*>(&chunk->m_data);
            self->m_colorVertexListSize = chunk->m_size >> 2;
            chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);

            if (!(parent->m_header->m_flags & 0x8)) {
                stock::CMapObjGroup_FixColorVertexAlpha(self, nullptr);
            }
        }

        if (self->m_flags & 0x1000) {
            uint32_t* header = reinterpret_cast<uint32_t*>(&chunk->m_data);
            self->m_liquidVerts.x = header[0];
            self->m_liquidVerts.y = header[1];
            self->m_liquidTiles.x = header[2];
            self->m_liquidTiles.y = header[3];
            self->m_liquidCorner = *reinterpret_cast<C3Vector*>(&header[4]);

            uint16_t materialId = *reinterpret_cast<uint16_t*>(&header[7]);
            uint8_t* data = reinterpret_cast<uint8_t*>(&header[7]) + 2;
            self->m_liquidVertexList = reinterpret_cast<SMOLiquidVert*>(data);
            data += 8 * self->m_liquidVerts.x * self->m_liquidVerts.y;
            self->m_liquidTileList = reinterpret_cast<SMOLTile*>(data);
            data += self->m_liquidTiles.x * self->m_liquidTiles.y;
            chunk = reinterpret_cast<SIffChunk*>(data);
            self->m_liquidMaterialId = materialId;

            if (!self->m_liquidType) {
                self->m_liquidType = stock::CMapObjGroup_GetLiquidType(self, nullptr, stock::CMapObjGroup_FindLiquidType(self, nullptr));
            }

            stock::CMapObjGroup_AllocVertArray(&self->m_liquidVertArray, self->m_liquidVerts.x * self->m_liquidVerts.y);
            stock::CMapObjGroup_GenLiquidVerts(self, nullptr);
        }

        if (self->m_flags & 0x20000) {
            self->m_stripIndices = reinterpret_cast<uint16_t*>(&chunk->m_data);
            self->m_stripIndexCount = chunk->m_size >> 1;
            chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size + 8);
            self->m_stripBatches = reinterpret_cast<uint8_t*>(chunk);

            if (stock::CMap_s_enableTriangleStrips) {
                for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_batchListCount); i++) {
                    self->m_batchList[i].m_indexStart = *reinterpret_cast<uint32_t*>(&self->m_stripBatches[8 * i]);
                    self->m_batchList[i].m_indexCount = *reinterpret_cast<uint16_t*>(&self->m_stripBatches[8 * i + 4]);
                }
            }
        }

        flags = self->m_flags;

        if (flags & 0x2000000) {
            self->m_textureVertexList2 = reinterpret_cast<C2Vector*>(&chunk->m_data);
            self->m_textureVertexList2Count = chunk->m_size >> 3;
            chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        }

        if (flags & 0x1000000) {
            self->m_colorVertexListExtra = reinterpret_cast<CImVector*>(&chunk->m_data);
            self->m_colorVertexListExtraSize = chunk->m_size >> 2;
        }
    }
}
