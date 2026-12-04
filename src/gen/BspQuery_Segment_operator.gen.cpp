// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery_Segment::operator. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/NTempest.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto NTempest_Intersect_00983490 = reinterpret_cast<bool(__cdecl*)(const C3Ray &, const C3Vector *, const uint16_t *, float *, C2Vector *, float)>(::wxl::offsets::NTempest::Intersect_983490);
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_testFaces = *reinterpret_cast<uint16_t(*)[8192]>(::wxl::offsets::BspQuery::testFaces);
            inline auto& BspQuery_hitFaces = *reinterpret_cast<uint16_t(*)[8192]>(::wxl::offsets::BspQuery::hitFaces);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
        }
    }

    // BspQuery_Segment::operator, Wow.exe 0x007C6C30 (thiscall).
    void __fastcall BspQuery_Segment_operator(BspQuery_Segment* self, void* /* edx */, uint16_t face)
    {
        uint16_t polyBits = *reinterpret_cast<const uint16_t*>(&self->m_faces[face]);

        if (self->m_faceIgnoreFlags & polyBits) {
            return;
        }

        uint8_t materialId = self->m_faces[face].m_materialId;
        uint16_t ignoreMask = (materialId == 0xFF || !self->m_materials[materialId].m_blendMode) ? 0x200 : 0x100;

        if (self->m_faceIgnoreFlags & ignoreMask) {
            return;
        }

        if (stock::BspQuery_testFaceSub >= 0x2000) {
            if (self->m_overflowFlags) {
                *self->m_overflowFlags |= 1;
            }

            return;
        }

        stock::BspQuery_testFaces[stock::BspQuery_testFaceSub++] = face;
        self->m_faces[face].m_flags |= 0x80;

        float t = 0.0f;

        if (!stock::NTempest_Intersect_00983490(self->m_ray, self->m_vertexList, &self->m_indices[3 * face], &t, nullptr, 0.0020000001f)) {
            return;
        }

        if (t < 0.0f || t > self->m_maxT) {
            return;
        }

        self->m_maxT = t;
        stock::BspQuery_hitFaces[0] = face;
        stock::BspQuery_hitFaceSub = 1;
        *self->m_hitT = t * self->m_oosegMag;

        if (*self->m_hitT > self->m_origHitT) {
            *self->m_hitT = self->m_origHitT;
        }
    }
}
