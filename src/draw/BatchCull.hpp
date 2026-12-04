// SPDX-License-Identifier: GPL-3.0-or-later
// The frustum test of each batch of a group the colour pass draws (CMapObj::CullBatch), for the batches of newer files
// too: they carry no box (draw/BatchBoxes.hpp), and the client lets them all through; each is tested here by the box of
// its vertices, made once a group. `batch cull:` in the log each minute gives the draws before and after, and the split
// groups drawn with their family or left out of the view it is seen through (SplitGroupsCull).

#pragma once

#include "draw/BatchBoxes.hpp"
#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw
{
    /// The boxes of the group's batches, made the first time it is drawn (again once its buffers change); null when the
    /// test is off, or the group has no batch without a box of its own, or no geometry in memory to read.
    const batchbox::Box* BatchBoxes(const client::CMapObjGroup* group);

    /// The group is freed.
    void ForgetBatchBoxes(const client::CMapObjGroup* group);

    /// CMapObj::CullBatch of the batch `index` of a group: a batch without a box of its own (flag 0x2, which the
    /// client never culls) tested by its box in `boxes`, the client's test else. `draws`: the draws the batch makes
    /// when it is drawn (a transition batch two), counted when our box leaves it out.
    bool CullBatch(client::SMOBatch& batch, const batchbox::Box* boxes, uint32_t index, uint32_t draws);

    /// A group drawn by the colour pass made `draws` draws; `skipped`: none of its batches was left to draw and its
    /// buffers and states were not set (SkipEmptyGroups); the log line once a minute.
    void NoteGroupDraws(uint32_t draws, bool skipped = false);

    /// A split group about to be drawn with the one of its family the client's portals reached (SplitGroupsCull):
    /// `outside` the view that one is seen through, and so not drawn (the log).
    void NoteSplitMember(bool outside);
}
