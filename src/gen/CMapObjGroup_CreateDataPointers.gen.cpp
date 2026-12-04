// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::CreateDataPointers. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CMapObjGroup.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CMapObjGroup_CreateOptionalDataPointers = reinterpret_cast<void(__fastcall*)(CMapObjGroup*, void*, SIffChunk *)>(::wxl::offsets::CMapObjGroup::CreateOptionalDataPointers);
        }
    }

    // CMapObjGroup::CreateDataPointers, Wow.exe 0x007D7F50 (thiscall).
    void __fastcall CMapObjGroup_CreateDataPointers(CMapObjGroup* self, void* /* edx */, SIffChunk * dataChunk)
    {
        SIffChunk* chunk = dataChunk;
        self->m_polyList = reinterpret_cast<SMOPoly*>(&chunk->m_data);
        self->m_polyListSize = chunk->m_size >> 1;

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_indices = reinterpret_cast<uint16_t*>(&chunk->m_data);
        self->m_indicesCount = chunk->m_size >> 1;

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_vertexList = reinterpret_cast<C3Vector*>(&chunk->m_data);
        self->m_vertexListCount = chunk->m_size / sizeof(C3Vector);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_normalList = reinterpret_cast<C3Vector*>(&chunk->m_data);
        self->m_normalListCount = chunk->m_size / sizeof(C3Vector);

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_textureVertexList = reinterpret_cast<C2Vector*>(&chunk->m_data);
        self->m_textureVertexListCount = chunk->m_size >> 3;

        chunk = reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size);
        self->m_batchList = reinterpret_cast<SMOBatch*>(&chunk->m_data);
        self->m_batchListCount = chunk->m_size / sizeof(SMOBatch);

        stock::CMapObjGroup_CreateOptionalDataPointers(self, nullptr, reinterpret_cast<SIffChunk*>(reinterpret_cast<uint8_t*>(&chunk->m_data) + chunk->m_size));
    }
}
