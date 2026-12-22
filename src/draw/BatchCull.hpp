// SPDX-License-Identifier: GPL-3.0-or-later
// The frustum test of each batch of a group the colour pass draws (CMapObj::CullBatch). The batches of newer files carry
// no box and the client lets them all through (MapObj.cpp, CMapObj::CullBatch; our wrap in
// native/CMapObj_CullBatch.cpp): they are drawn as it draws them, the group's own test alone applying. A test by the box
// of their vertices was tried and left out: it changed what was drawn as the camera turned (Black Rook Hold). `batch
// cull:` in the log each minute gives the draws, and the split groups drawn with their family or left out of the view
// it is seen through (SplitGroupsCull).

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw
{
    /// CMapObj::CullBatch, the client's test (through our wrap: a batch without a box of its own is never culled).
    bool CullBatch(client::SMOBatch& batch);

    /// A group drawn by the colour pass made `draws` draws (none: every batch drawn already this frame or outside the
    /// view, its buffers and states set all the same, as the client sets them); the log line once a minute.
    void NoteGroupDraws(uint32_t draws);

    /// A split group about to be drawn with the one of its family the client's portals reached (SplitGroupsCull):
    /// `outside` the view that one is seen through, and so not drawn (the log).
    void NoteSplitMember(bool outside);
}
