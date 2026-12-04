// SPDX-License-Identifier: GPL-3.0-or-later
// A group the extension leaves out, kept as the client keeps a group with nothing in it: loaded, so the client neither
// asks for it again nor stands its loading barrier around it (CMap::PrepareMapObjDefs adds one for every group of a
// prepared def that is not loaded).

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::bind
{
    /// The group at `index` of `parent` made loaded and empty: no batches, vertices, doodads, lights, liquid or portals,
    /// an empty BSP tree (one leaf without faces, which every query of the client walks safely), its MOGI box and
    /// flags without the chunk flags and with 0x80 (unreachable: no collision, ray or link query enters it). Linked to
    /// its root's groups as a made group is. A group already loaded is left as it is.
    void MakeEmptyGroup(client::CMapObjGroup* group, client::CMapObj* parent, uint32_t index);

    /// A BSP of one leaf without faces over the group's box: every query of it answers nothing (a LOD level group).
    void GiveEmptyBsp(client::CMapObjGroup* group);
}
