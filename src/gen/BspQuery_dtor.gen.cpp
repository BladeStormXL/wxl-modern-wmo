// SPDX-License-Identifier: GPL-3.0-or-later
// BspQuery::~BspQuery. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/BspQuery.hpp"

namespace wxl_modern_wmo::gen
{
    namespace
    {
        namespace stock
        {
            inline auto& BspQuery_testFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::testFaceSub);
            inline auto& BspQuery_testFaces = *reinterpret_cast<uint16_t(*)[8192]>(::wxl::offsets::BspQuery::testFaces);
            inline auto& BspQuery_hitFaceSub = *reinterpret_cast<uint32_t*>(::wxl::offsets::BspQuery::hitFaceSub);
        }
    }

    // BspQuery::~BspQuery, Wow.exe 0x007C7610 (thiscall).
    void __fastcall BspQuery_dtor(BspQuery* self, void* /* edx */)
    {
        while (stock::BspQuery_testFaceSub) {
            stock::BspQuery_testFaceSub--;
            self->m_faces[stock::BspQuery_testFaces[stock::BspQuery_testFaceSub]].m_flags &= ~0x80;
        }

        stock::BspQuery_hitFaceSub = 0;
        stock::BspQuery_testFaceSub = 0;
    }
}
