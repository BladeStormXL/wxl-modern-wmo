// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObjGroup::GetTrisFromQuery reading a query's faces from our arrays (bind::g_testFaces, bind::g_hitFaces, which
// the native face readers fill past the client's 8,192), and making a batch of as many hits as the limit given.

#include "native/ClientPatches.hpp"

#include "bind/QueryFaces.hpp"

#include "wxl/offsets/BspQuery.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"

namespace wxl_modern_wmo::patch
{
    std::vector<Site> QueryResultSites(uint32_t hitLimit)
    {
        namespace off = ::wxl::offsets;
        const uintptr_t at = off::CMapObjGroup::GetTrisFromQuery;
        const auto address = [](const uint16_t* faces) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(faces)); };
        const auto client = [](uintptr_t faces) { return static_cast<uint32_t>(faces); };
        // The face index pool's store (sub edi, hitFaces at 0x007C7E0F, then [edi + edx*2 + hitFaces] at 0x007C7E2E)
        // takes the client's address twice to cancel it: both stay.
        return {
            // 0x007C7B25: movzx edi, word [eax*2 + testFaces] (the tested faces shown, query debug display)
            Operand("CMapObjGroup::GetTrisFromQuery: tested faces", at + 0x49, client(off::BspQuery::testFaces),
                    address(bind::g_testFaces)),
            // 0x007C7C34: movzx edi, word [eax*2 + hitFaces] (the faces hit shown, query debug display)
            Operand("CMapObjGroup::GetTrisFromQuery: faces hit shown", at + 0x158, client(off::BspQuery::hitFaces),
                    address(bind::g_hitFaces)),
            // 0x007C7D36: cmp eax, 0x2000 (more hits: no batch)
            Operand("CMapObjGroup::GetTrisFromQuery: hit limit", at + 0x257, bind::kClientQueryFaces, hitLimit),
            // 0x007C7E26: movzx ecx, word [edx*2 + hitFaces] (the batch's faces copied)
            Operand("CMapObjGroup::GetTrisFromQuery: faces hit", at + 0x34A, client(off::BspQuery::hitFaces),
                    address(bind::g_hitFaces)),
        };
    }
}
