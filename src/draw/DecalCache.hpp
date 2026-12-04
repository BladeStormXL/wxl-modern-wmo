// SPDX-License-Identifier: GPL-3.0-or-later
// The decal batches of each group the client draws, found the first time the group is drawn.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw
{
    /// One flag per batch of the group (see decals::Detect), made once from its vertices, indices and materials; null when
    /// the group has no geometry in memory to look at.
    const uint8_t* DecalFlags(const client::CMapObj* root, const client::CMapObjGroup* group);

    /// The group is freed.
    void ForgetDecals(const client::CMapObjGroup* group);

    /// A frame passed: DecalsPerFrame groups may be looked at in the next.
    void DecalsFrame();
}
