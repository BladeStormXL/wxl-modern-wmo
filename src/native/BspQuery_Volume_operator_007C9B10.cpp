// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery_Volume<CAaBox>::operator(): a face's flags read at the record size of the faces walked,
// the faces tested and hit in our arrays.

// baseline: gen/BspQuery_Volume_operator_007C9B10.gen.cpp 0x30e2fa6bbca0074c

#include "gen/Types.gen.hpp"
#include "bind/QueryFaces.hpp"
#include "bind/Polys.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/free/T.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto TriangleOutsideAaBox = reinterpret_cast<bool(__cdecl*)(const CAaBox *, const C3Vector *, const C3Vector *, const C3Vector *)>(::wxl::offsets::TriangleOutsideAaBox);
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
        }
    }

    // BspQuery_Volume::operator (wxl::offsets::BspQuery_Volume_CAaBox::operator_call, thiscall).
    void __fastcall BspQuery_Volume_operator_007C9B10(BspQuery_Volume_CAaBox* self, void* /* edx */, uint16_t face)
    {
        const uint32_t size = bind::g_polyQuery.size;

        if (self->m_faceIgnoreFlags & bind::FaceFlags(self->m_faces, face, size)) {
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
        const uint16_t* indices = &self->m_indices[3 * face];

        if (!stock::TriangleOutsideAaBox(self->m_volume, &self->m_vertexList[indices[0]], &self->m_vertexList[indices[1]], &self->m_vertexList[indices[2]])) {
            bind::RecordHit(stock::BspQuery_hitFaceSub++, face);
        }
    }
}
