// SPDX-License-Identifier: GPL-3.0-or-later
// The end of a client BSP query over a group: clears the visited mark (0x80) from the flags byte of every face the
// query tested, read from our test list at the group's face record size, then sets the client's tested and hit face
// counters back to zero.

#include "native/Natives.hpp"

#include "bind/Polys.hpp"
#include "bind/QueryFaces.hpp"

#include "wxl/offsets/BspQuery.hpp"

#include <algorithm>
#include <cstdint>

namespace wxl_modern_wmo::native
{
    namespace
    {
        constexpr uint8_t kFaceVisited = 0x80;   ///< set on a face's flags byte once a query has tested it
    }

    void __fastcall BspQuery_dtor(client::BspQuery* self, void*)
    {
        auto& testedCount = *reinterpret_cast<uint32_t*>(wxl::offsets::BspQuery::testFaceSub);
        auto& hitCount = *reinterpret_cast<uint32_t*>(wxl::offsets::BspQuery::hitFaceSub);

        // Our list holds kQueryFaces entries: a larger count is never produced and is not read past.
        const uint32_t tested = std::min(testedCount, bind::kQueryFaces);
        const uint32_t recordSize = bind::g_polyQuery.size;
        for (uint32_t i = 0; i < tested; ++i)
            bind::FaceFlags(self->m_faces, bind::g_testFaces[i], recordSize) &= static_cast<uint8_t>(~kFaceVisited);

        testedCount = 0;
        hitCount = 0;
    }
}
