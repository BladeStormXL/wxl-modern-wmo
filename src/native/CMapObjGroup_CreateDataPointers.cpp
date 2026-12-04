// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::CreateDataPointers by tag: the polys (MOPY, else MPY2), indices, vertices, normals, texture
// coordinates and batches wherever the file keeps them, a chunk the group lacks an empty slot.

// baseline: gen/CMapObjGroup_CreateDataPointers.gen.cpp 0x7ba125ad5d9c29c4

#include "gen/Types.gen.hpp"
#include "bind/GroupChunks.hpp"
#include "native/Natives.hpp"
#include "bind/Features.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        template <class T>
        T* Data(const bind::Slot& s)
        {
            return reinterpret_cast<T*>(s ? s.data : bind::EmptySlot());
        }
    }

    // CMapObjGroup::CreateDataPointers (wxl::offsets::CMapObjGroup::CreateDataPointers, thiscall).
    void __fastcall CMapObjGroup_CreateDataPointers(CMapObjGroup* self, void* /* edx */, SIffChunk * dataChunk)
    {
        uint8_t* begin = reinterpret_cast<uint8_t*>(dataChunk);
        uint8_t* end = begin;
        uint8_t* data;
        if (bind::MogpData(static_cast<uint8_t*>(self->m_filePtr), static_cast<uint32_t>(self->m_fileSize), data, end) &&
            (begin < data || begin > end))
            end = begin;     // a cursor outside the group's MOGP: nothing to read there
        bind::GroupChunks g;
        bind::IndexGroup(begin, end, g);

        // MPY2 where the file keeps no MOPY: 4-byte faces, read at that size by every face reader.
        const bool wide = !g.mopy && g.mpy2 && bind::g_features.widePolys;
        self->m_polyList = Data<SMOPoly>(wide ? g.mpy2 : g.mopy);
        self->m_polyListSize = wide ? g.mpy2.size >> 2 : g.mopy.size >> 1;
        self->m_indices = Data<uint16_t>(g.movi);
        self->m_indicesCount = g.movi.size >> 1;
        self->m_vertexList = Data<C3Vector>(g.movt);
        self->m_vertexListCount = g.movt.size / sizeof(C3Vector);
        self->m_normalList = Data<C3Vector>(g.monr);
        self->m_normalListCount = g.monr.size / sizeof(C3Vector);
        self->m_textureVertexList = Data<C2Vector>(g.motv[0]);
        self->m_textureVertexListCount = g.motv[0].size >> 3;
        self->m_batchList = Data<SMOBatch>(g.moba);
        self->m_batchListCount = g.moba.size / sizeof(SMOBatch);

        CMapObjGroup_CreateOptionalDataPointers(self, nullptr, dataChunk);
    }
}
