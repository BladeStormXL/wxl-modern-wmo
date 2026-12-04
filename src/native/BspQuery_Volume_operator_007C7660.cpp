// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery_Volume<CWFrustum>::operator(): a face's flags read at the record size of the faces walked,
// the faces tested and hit in our arrays.

// baseline: gen/BspQuery_Volume_operator_007C7660.gen.cpp 0x4fa7c9a7c08fb681

#include "gen/Types.gen.hpp"
#include "bind/QueryFaces.hpp"
#include "bind/Polys.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/free/Q.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline const auto QueryCull = reinterpret_cast<bool(__cdecl*)(const CWFrustum *, const C3Vector *, const C3Vector *, const C3Vector *)>(::wxl::offsets::QueryCull);
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
        }
    }

    // BspQuery_Volume::operator (wxl::offsets::BspQuery_Volume_CWFrustum::operator_call, thiscall).
    void __fastcall BspQuery_Volume_operator_007C7660(BspQuery_Volume_CWFrustum* self, void* /* edx */, uint16_t face)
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

        if (!stock::QueryCull(self->m_volume, &self->m_vertexList[indices[0]], &self->m_vertexList[indices[1]], &self->m_vertexList[indices[2]])) {
            bind::RecordHit(stock::BspQuery_hitFaceSub++, face);
        }
    }
}
