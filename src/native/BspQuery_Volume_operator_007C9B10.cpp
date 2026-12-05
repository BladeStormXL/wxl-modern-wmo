// SPDX-License-Identifier: GPL-3.0-or-later
// One face of a BSP leaf in a box query (every face touching an axis-aligned box), when the leaf has no digest. The
// face is left alone when its flags byte (MOPY's, or the low byte of MPY2's flags) shares a bit with the query's
// ignore flags. Once the test limit is reached, such a face only sets the overflow bit of the word the query points at.
// Otherwise it is recorded in our test list and marked visited (0x80) at the group's face record size, then appended to
// the hits unless the client's TriangleOutsideAaBox finds its triangle wholly outside the box.

#include "native/Natives.hpp"

#include "native/BspQuery_Volume.hpp"

#include "wxl/offsets/free/T.hpp"

#include <cstdint>

namespace wxl_modern_wmo::native
{
    void __fastcall BspQuery_Volume_operator_007C9B10(client::BspQuery_Volume_CAaBox* self, void*, uint16_t face)
    {
        volume::QueryFace<client::CAaBox>(*self, face, wxl::offsets::TriangleOutsideAaBox);
    }
}
