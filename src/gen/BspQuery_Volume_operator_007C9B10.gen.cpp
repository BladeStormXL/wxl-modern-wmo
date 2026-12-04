// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery_Volume::operator. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/free/T.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto TriangleOutsideAaBox = reinterpret_cast<bool(__cdecl*)(const CAaBox *, const C3Vector *, const C3Vector *, const C3Vector *)>(::wxl::offsets::TriangleOutsideAaBox);
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_testFaces = *reinterpret_cast<uint16_t(*)[8192]>(::wxl::offsets::BspQuery::testFaces);
            inline auto& BspQuery_hitFaces = *reinterpret_cast<uint16_t(*)[8192]>(::wxl::offsets::BspQuery::hitFaces);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
        }
    }

    // BspQuery_Volume::operator, Wow.exe 0x007C9B10 (thiscall).
    void __fastcall BspQuery_Volume_operator_007C9B10(BspQuery_Volume_CAaBox* self, void* /* edx */, uint16_t face)
    {
        if (self->m_faceIgnoreFlags & *reinterpret_cast<const uint8_t*>(&self->m_faces[face])) {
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
        const uint16_t* indices = &self->m_indices[3 * face];

        if (!stock::TriangleOutsideAaBox(self->m_volume, &self->m_vertexList[indices[0]], &self->m_vertexList[indices[1]], &self->m_vertexList[indices[2]])) {
            stock::BspQuery_hitFaces[stock::BspQuery_hitFaceSub++] = face;
        }
    }
}
