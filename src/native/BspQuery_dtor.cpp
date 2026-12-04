// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery::~BspQuery: the visited marks taken back at the record size of the faces walked,
// the faces tested and hit in our arrays.

// baseline: gen/BspQuery_dtor.gen.cpp 0x5170bf0d77eebeba

#include "gen/Types.gen.hpp"
#include "bind/QueryFaces.hpp"
#include "bind/Polys.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::gen;

    namespace
    {
        namespace stock
        {
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
        }
    }

    // BspQuery::~BspQuery (wxl::offsets::BspQuery::dtor, thiscall).
    void __fastcall BspQuery_dtor(BspQuery* self, void* /* edx */)
    {
        while (stock::BspQuery_testFaceSub) {
            stock::BspQuery_testFaceSub--;
            bind::FaceFlags(self->m_faces, bind::g_testFaces[stock::BspQuery_testFaceSub], bind::g_polyQuery.size) &= ~0x80;
        }

        stock::BspQuery_hitFaceSub = 0;
        stock::BspQuery_testFaceSub = 0;
    }
}
