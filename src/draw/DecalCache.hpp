// SPDX-License-Identifier: GPL-3.0-or-later
// The decal batches of each group the client draws, found the first time the group is drawn.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw
{
    /// One flag for each of the group's first `batches` (see decals::Detect; the client's count, or its file's for a renderer that
    /// draws those the client does not), made once from its vertices, indices and materials; null when
    /// the group has no geometry in memory to look at.
    const uint8_t* DecalFlags(const client::CMapObj* root, const client::CMapObjGroup* group, uint32_t batches);

    /// The group is freed.
    void ForgetDecals(const client::CMapObjGroup* group);

    /// A frame passed: DecalsPerFrame groups may be looked at in the next.
    void DecalsFrame();
}
