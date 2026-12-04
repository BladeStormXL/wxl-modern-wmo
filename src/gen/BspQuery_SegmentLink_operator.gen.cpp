// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery_SegmentLink::operator. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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
        }
    }

    // BspQuery_SegmentLink::operator, Wow.exe 0x007C6600 (thiscall).
    void __fastcall BspQuery_SegmentLink_operator(BspQuery_SegmentLink* self, void* /* edx */, uint16_t face)
    {
        uint8_t flags = self->m_faces[face].m_flags;

        if (flags & self->m_faceIgnoreFlags) {
            return;
        }

        if (stock::BspQuery_testFaceSub >= 0x2000) {
            return;
        }

        stock::BspQuery_testFaces[stock::BspQuery_testFaceSub++] = face;
        self->m_faces[face].m_flags |= 0x80;

        float t = 0.0f;

        if (!stock::NTempest_Intersect_00983490(self->m_ray, self->m_vertexList, &self->m_indices[3 * face], &t, nullptr, 0.0020000001f)) {
            return;
        }

        if (flags & 0x20) {
            if (t < 0.0f) {
                return;
            }

            if (t <= self->m_interiorT) {
                self->m_interiorT = t;
                self->m_interiorFace = face;
            }

            if (t <= self->m_groundT) {
                self->m_groundFace = face;
                self->m_groundT = t;
            }
        } else if (flags & 0x8) {
            if (t >= 0.0f && t <= self->m_interiorT) {
                self->m_interiorFace = face;
                self->m_interiorT = t;
            }
        } else if (flags & 0x4) {
            if (t >= 0.0f && t <= self->m_groundT) {
                self->m_groundFace = face;
                self->m_groundT = t;
            }
        }
    }
}
