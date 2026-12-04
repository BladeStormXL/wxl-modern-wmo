// SPDX-License-Identifier: GPL-3.0-or-later
// Split groups (newer files, from 9.2 on): a "parent split" group and its "split children" are one room cut in pieces.
// The children carry no portal: the portals in and out are the parent's, and newer clients draw the children whenever
// the parent passes the portal test (MOGP "Split Groups": SMOGroupFlags2 0x40 isSplitGroupParent, 0x80
// isSplitGroupChild; a child's MOGP 0x40 is its parent's index; the flags are in wxl/formats/WmoFormat.hpp). The client
// knows none of it: through its portals it never reaches a child, and from inside a child (no portal) it reaches
// nothing else. Measured on Floodgate's 11du_floodgate_dam_01: 16 groups, 4 portals; groups 1, 2, 3 children of 0, 5 of
// 4, 7, 8, 9 of 6, 11, 12, 13 of 10.
//
// The fix keeps the client's traversal: the client's callback for a group it reaches (CMapObjDef::GroupRenderCallback,
// wxl::offsets::CWorldScene::AddMapObjDefGroupToSortTable: the def group linked to the render list with the current portal frustum) is called for the rest of the
// group's family at that moment, and a viewer standing in a child starts the traversal from its parent too.

#pragma once

#include <cstdint>
#include <vector>

namespace wxl_modern_wmo::bind::split
{
    /// The rest of `index`'s family, given each group's parent plus one (0: not a child) over `count` groups: a parent's
    /// children; a child's parent and its siblings. Empty for a group of no family.
    void Family(const uint16_t* parentPlus1, uint32_t count, uint32_t index, std::vector<uint32_t>& out);

    /// The viewer's groups with, after them, the parent of each that is a child (once each, none already there).
    void ViewerStarts(const uint16_t* parentPlus1, uint32_t count, const uint32_t* groups, uint32_t groupCount, std::vector<uint32_t>& out);

    /// A child's parent plus one from its MOGP header's flags2 (0x3C) and parent index (0x40); 0 when it is no child or
    /// the index is out of `count`.
    uint16_t ParentPlus1(uint32_t flags2, uint32_t splitIndices, uint32_t count);
}
