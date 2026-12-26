// SPDX-License-Identifier: GPL-3.0-or-later
// The first list of vertex colours of a group as its file has it, kept where the client writes over it in the file's own
// memory: once as it makes the group (CMapObjGroup::FixColorVertexAlpha, Wow.exe 0x007D7380: another formula, the alpha 255
// but for the door batches) and once at its first draw (AttenTransVerts, 0x007D78C0: the door batches' vertices by their
// distance to the portals). Made only for a renderer that draws the buildings from their files; freed with the group. The
// account "wmo.group.colours" has the bytes.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::building::colours
{
    /// Whether the client writes over the first list of colours of a group that has one: `rootFlags` MOHD's, `groupFlags`
    /// and `doorBatches` MOGP's.
    bool Written(uint32_t rootFlags, uint32_t groupFlags, uint32_t doorBatches);

    /// A copy of the list, in place of one the group had.
    void Keep(const client::CMapObjGroup* group, const uint8_t* list, uint32_t size);

    /// The group's copy and its bytes, or null.
    const uint8_t* Of(const client::CMapObjGroup* group, uint32_t& size);

    /// The group is freed, or read again.
    void Drop(const client::CMapObjGroup* group);

    struct Held
    {
        uint32_t groups = 0;
        uint64_t bytes = 0;
    };
    Held Now();
}
