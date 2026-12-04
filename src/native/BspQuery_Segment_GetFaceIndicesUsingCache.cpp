// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery_Segment::GetFaceIndicesUsingCache: a face's flags and material read at the record size of the faces walked,
// the faces tested and hit in our arrays.

// baseline: gen/BspQuery_Segment_GetFaceIndicesUsingCache.gen.cpp 0x15f16574548cd322

#include "gen/Types.gen.hpp"
#include "bind/QueryFaces.hpp"
#include "bind/Polys.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/CAaBspDigestCache.hpp"
#include "wxl/offsets/NTempest.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CAaBspDigestCache_GetDigest = reinterpret_cast<CAaBspNodeDigest *(__fastcall*)(CAaBspDigestCache*, void*, const CAaBsp &, const CAaBspNode *, SMOPoly *, const C3Vector *, const uint16_t *)>(::wxl::offsets::CAaBspDigestCache::GetDigest);
            inline const auto NTempest_Intersect_00983490 = reinterpret_cast<bool(__cdecl*)(const C3Ray &, const C3Vector *, const uint16_t *, float *, C2Vector *, float)>(::wxl::offsets::NTempest::Intersect_983490);
            inline auto& g_BspDigestCache = *reinterpret_cast<CAaBspDigestCache **>(::wxl::offsets::g_BspDigestCache);
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
        }
    }

    // BspQuery_Segment::GetFaceIndicesUsingCache (wxl::offsets::BspQuery_Segment::GetFaceIndicesUsingCache, thiscall).
    bool __fastcall BspQuery_Segment_GetFaceIndicesUsingCache(BspQuery_Segment* self, void* /* edx */, const CAaBsp & aaBsp, const CAaBspNode * node)
    {
        if (!stock::g_BspDigestCache) {
            return false;
        }

        CAaBspNodeDigest* digest = stock::CAaBspDigestCache_GetDigest(stock::g_BspDigestCache, nullptr, aaBsp, node, self->m_faces, self->m_vertexList, self->m_indices);

        if (!digest) {
            return false;
        }

        float maxX = self->m_seg.t.x;
        float maxY = self->m_seg.t.y;
        float minX = self->m_seg.b.x;
        float maxZ = self->m_seg.t.z;

        if (minX > maxX) {
            minX = self->m_seg.t.x;
            maxX = self->m_seg.b.x;
        }

        float minY = self->m_seg.b.y;

        if (minY > maxY) {
            minY = self->m_seg.t.y;
            maxY = self->m_seg.b.y;
        }

        float minZ = self->m_seg.b.z;

        if (minZ > maxZ) {
            minZ = self->m_seg.t.z;
            maxZ = self->m_seg.b.z;
        }

        minX -= 0.0099999998f;
        maxX += 0.0099999998f;
        minY -= 0.0099999998f;
        maxY += 0.0099999998f;
        minZ -= 0.0099999998f;
        maxZ += 0.0099999998f;

        uint8_t outcodes[450];

        for (uint32_t i = 0; i < digest->m_nVertices; i++) {
            const C3Vector& vertex = digest->m_vertices[i];
            uint8_t code = 0;

            if (minX > vertex.x) {
                code = 0x20;
            }

            if (maxX < vertex.x) {
                code |= 0x10;
            }

            if (minY > vertex.y) {
                code |= 0x8;
            }

            if (maxY < vertex.y) {
                code |= 0x4;
            }

            if (minZ > vertex.z) {
                code |= 0x2;
            }

            if (maxZ < vertex.z) {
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

            const uint32_t size = bind::g_polyQuery.size;
            uint8_t& flags = bind::FaceFlags(self->m_faces, face, size);

            if (ignore & flags) {
                continue;
            }

            const uint32_t materialId = bind::FaceMaterial(self->m_faces, face, size, bind::g_polyQuery.materials);
            uint16_t ignoreMask = (bind::NoMaterial(materialId, size) || !self->m_materials[materialId].m_blendMode) ? 0x200 : 0x100;

            if (ignore & ignoreMask) {
                continue;
            }

            if (stock::BspQuery_testFaceSub >= bind::TestLimit()) {
                if (self->m_overflowFlags) {
                    *self->m_overflowFlags |= 1;
                }

                break;
            }

            bind::g_testFaces[stock::BspQuery_testFaceSub++] = face;
            flags |= 0x80;

            const uint16_t* verts = &digest->m_faceVertexIndices[3 * i];

            if (outcodes[verts[0]] & outcodes[verts[1]] & outcodes[verts[2]] & 0x3F) {
                continue;
            }

            float t = 0.0f;

            if (!stock::NTempest_Intersect_00983490(self->m_ray, digest->m_vertices, verts, &t, nullptr, 0.0020000001f)) {
                continue;
            }

            if (t < 0.0f || t > self->m_maxT) {
                continue;
            }

            self->m_maxT = t;
            bind::RecordHit(0, face);
            stock::BspQuery_hitFaceSub = 1;
            *self->m_hitT = t * self->m_oosegMag;

            if (*self->m_hitT > self->m_origHitT) {
                *self->m_hitT = self->m_origHitT;
            }
        }

        return true;
    }
}
