// SPDX-License-Identifier: GPL-3.0-or-later
// A group's six required data (faces, indices, vertices, normals, texture coordinates, batches) pointed at in its file's
// buffer, each found by its tag among the MOGP sub-chunks from the cursor to the end of MOGP, wherever the file puts
// it; one the file lacks points at the shared zero block with a count of 0. Faces are MOPY's 2-byte records, or MPY2's
// 4-byte ones when the file has no MOPY and wide faces are read. The optional data follow from the same cursor.

#include "native/Natives.hpp"

#include "bind/Features.hpp"
#include "bind/GroupChunks.hpp"

#include "wxl/formats/WmoFormat.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native
{
    namespace
    {
        namespace wmo = ::wxl::formats::wmo;

        constexpr uint32_t kVectorSize = 12;   ///< C3Vector: MOVT, MONR
        constexpr uint32_t kUvSize = 8;        ///< C2Vector: MOTV
        constexpr uint32_t kIndexSize = 2;     ///< MOVI
        constexpr uint32_t kBatchSize = 24;    ///< SMOBatch: MOBA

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

        /// A slot's data, or the shared zero block when the file lacks the chunk.
        template <class T>
        T* Data(const bind::Slot& slot)
        {
            return reinterpret_cast<T*>(slot ? slot.data : bind::EmptySlot());
        }

        /// A slot's whole records (0 when the file lacks the chunk).
        int32_t Count(const bind::Slot& slot, uint32_t recordSize)
        {
            return static_cast<int32_t>(slot.size / recordSize);
        }
    }

    void __fastcall CMapObjGroup_CreateDataPointers(client::CMapObjGroup* self, void* /*edx*/, client::SIffChunk* dataChunk)
    {
        bind::GroupChunks chunks;
        ChunksFrom(self, dataChunk, chunks);

        const bool wideFaces = !chunks.mopy && chunks.mpy2 && bind::g_features.widePolys;
        const bind::Slot& faces = wideFaces ? chunks.mpy2 : chunks.mopy;
        self->m_polyList = Data<client::SMOPoly>(faces);
        self->m_polyListSize = Count(faces, wideFaces ? wmo::kWidePolySize : wmo::kPolySize);

        self->m_indices = Data<uint16_t>(chunks.movi);
        self->m_indicesCount = Count(chunks.movi, kIndexSize);

        self->m_vertexList = Data<client::C3Vector>(chunks.movt);
        self->m_vertexListCount = Count(chunks.movt, kVectorSize);

        self->m_normalList = Data<client::C3Vector>(chunks.monr);
        self->m_normalListCount = Count(chunks.monr, kVectorSize);

        const bind::Slot firstUv = chunks.motvCount ? chunks.motv[0] : bind::Slot{};
        self->m_textureVertexList = Data<client::C2Vector>(firstUv);
        self->m_textureVertexListCount = Count(firstUv, kUvSize);

        self->m_batchList = Data<client::SMOBatch>(chunks.moba);
        self->m_batchListCount = Count(chunks.moba, kBatchSize);

        CMapObjGroup_CreateOptionalDataPointers(self, nullptr, dataChunk);
    }
}
