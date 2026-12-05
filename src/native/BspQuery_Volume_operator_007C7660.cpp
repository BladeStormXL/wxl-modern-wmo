// SPDX-License-Identifier: GPL-3.0-or-later
// One face of a BSP leaf in a frustum query (every face touching a frustum); the frustum query has no digest, so every
// face of every leaf comes here. The face is left alone when its flags byte (MOPY's, or the low byte of MPY2's flags)
// shares a bit with the query's ignore flags. Once the test limit is reached, such a face only sets the overflow bit of
// the word the query points at. Otherwise it is recorded in our test list and marked visited (0x80) at the group's face
// record size, then appended to the hits unless the client's QueryCull finds its triangle wholly outside the frustum.

#include "native/Natives.hpp"

#include "native/BspQuery_Volume.hpp"

#include "wxl/offsets/free/Q.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native
{
    void __fastcall BspQuery_Volume_operator_007C7660(client::BspQuery_Volume_CWFrustum* self, void*, uint16_t face)
    {
        volume::QueryFace<client::CWFrustum>(*self, face, wxl::offsets::QueryCull);
    }
}
