// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery_Volume::GetFaceIndicesUsingCache. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/CAaBspDigestCache.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CAaBspDigestCache_GetDigest = reinterpret_cast<CAaBspNodeDigest *(__fastcall*)(CAaBspDigestCache*, void*, const CAaBsp &, const CAaBspNode *, SMOPoly *, const C3Vector *, const uint16_t *)>(::wxl::offsets::CAaBspDigestCache::GetDigest);
            inline auto& g_BspDigestCache = *reinterpret_cast<CAaBspDigestCache **>(::wxl::offsets::g_BspDigestCache);
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_testFaces = *reinterpret_cast<uint16_t(*)[8192]>(::wxl::offsets::BspQuery::testFaces);
            inline auto& BspQuery_hitFaces = *reinterpret_cast<uint16_t(*)[8192]>(::wxl::offsets::BspQuery::hitFaces);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
        }
    }

    // BspQuery_Volume::GetFaceIndicesUsingCache, Wow.exe 0x007C7230 (thiscall).
    bool __fastcall BspQuery_Volume_GetFaceIndicesUsingCache(BspQuery_Volume_CAaBox* self, void* /* edx */, const CAaBsp & aaBsp, const CAaBspNode * node)
    {
        if (!stock::g_BspDigestCache) {
            return false;
        }

        CAaBspNodeDigest* digest = stock::CAaBspDigestCache_GetDigest(stock::g_BspDigestCache, nullptr, aaBsp, node, self->m_faces, self->m_vertexList, self->m_indices);

        if (!digest) {
            return false;
        }

        const CAaBox* box = self->m_volume;
        uint8_t outcodes[452];

        for (uint32_t i = 0; i < digest->m_nVertices; i++) {
            const C3Vector& vertex = digest->m_vertices[i];
            uint8_t code = 0;

            if (box->b.x >= vertex.x) {
                code = 0x20;
            }

            if (box->t.x <= vertex.x) {
                code |= 0x10;
            }

            if (box->b.y >= vertex.y) {
                code |= 0x8;
            }

            if (box->t.y <= vertex.y) {
                code |= 0x4;
            }

            if (box->b.z >= vertex.z) {
                code |= 0x2;
            }

            if (box->t.z <= vertex.z) {
                code |= 0x1;
            }

            outcodes[i] = code;
        }

        for (uint32_t i = 0; i < digest->m_nFaces; i++) {
            uint16_t ignore = self->m_faceIgnoreFlags;
            uint16_t face = digest->m_faceIndices[i];

            if (ignore & digest->m_faceFlags[i]) {
                continue;
            }

            if (ignore & *reinterpret_cast<const uint8_t*>(&self->m_faces[face])) {
                continue;
            }

            if (stock::BspQuery_testFaceSub >= 0x2000) {
                if (self->m_overflowFlags) {
                    *self->m_overflowFlags |= 1;
                }

                break;
            }

            stock::BspQuery_testFaces[stock::BspQuery_testFaceSub++] = face;
            self->m_faces[face].m_flags |= 0x80;
            const uint16_t* verts = &digest->m_faceVertexIndices[3 * i];

            if (!(outcodes[verts[0]] & outcodes[verts[1]] & outcodes[verts[2]] & 0x3F)) {
                stock::BspQuery_hitFaces[stock::BspQuery_hitFaceSub++] = face;
            }
        }

        return true;
    }
}
