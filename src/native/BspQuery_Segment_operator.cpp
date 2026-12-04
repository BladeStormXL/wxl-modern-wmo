// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery_Segment::operator(): a face's flags and material read at the record size of the faces walked (MOPY or MPY2),
// the faces tested and hit in our arrays.

// baseline: gen/BspQuery_Segment_operator.gen.cpp 0x11acf059b255e648

#include "gen/Types.gen.hpp"
#include "bind/QueryFaces.hpp"
#include "bind/Polys.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/NTempest.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto NTempest_Intersect_00983490 = reinterpret_cast<bool(__cdecl*)(const C3Ray &, const C3Vector *, const uint16_t *, float *, C2Vector *, float)>(::wxl::offsets::NTempest::Intersect_983490);
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
        }
    }

    // BspQuery_Segment::operator (wxl::offsets::BspQuery_Segment::operator_call, thiscall).
    void __fastcall BspQuery_Segment_operator(BspQuery_Segment* self, void* /* edx */, uint16_t face)
    {
        const uint32_t size = bind::g_polyQuery.size;
        uint16_t polyBits = bind::FaceBits(self->m_faces, face, size);

        if (self->m_faceIgnoreFlags & polyBits) {
            return;
        }

        uint32_t materialId = bind::FaceMaterial(self->m_faces, face, size, bind::g_polyQuery.materials);
        uint16_t ignoreMask = (bind::NoMaterial(materialId, size) || !self->m_materials[materialId].m_blendMode) ? 0x200 : 0x100;

        if (self->m_faceIgnoreFlags & ignoreMask) {
            return;
        }

        if (stock::BspQuery_testFaceSub >= bind::TestLimit()) {
            if (self->m_overflowFlags) {
                *self->m_overflowFlags |= 1;
            }

            return;
        }

        bind::g_testFaces[stock::BspQuery_testFaceSub++] = face;
        bind::FaceFlags(self->m_faces, face, size) |= 0x80;

        float t = 0.0f;

        if (!stock::NTempest_Intersect_00983490(self->m_ray, self->m_vertexList, &self->m_indices[3 * face], &t, nullptr, 0.0020000001f)) {
            return;
        }

        if (t < 0.0f || t > self->m_maxT) {
            return;
        }

        self->m_maxT = t;
        bind::RecordHit(0, face);
        stock::BspQuery_hitFaceSub = 1;
        *self->m_hitT = t * self->m_oosegMag;

        if (*self->m_hitT > self->m_origHitT) {
            *self->m_hitT = self->m_origHitT;
        }
    }
}
