// SPDX-License-Identifier: GPL-3.0-or-later
// The decal batches of each group the client draws, found the first time the group is drawn.

#pragma once

#include "gen/Types.gen.hpp"

#include <cstdint>

namespace wxl_modern_wmo::draw
{
    /// One flag per batch of the group (see decals::Detect), made once from its vertices, indices and materials; null when
    /// the group has no geometry in memory to look at.
    const uint8_t* DecalFlags(const gen::CMapObj* root, const gen::CMapObjGroup* group);

    /// The group is freed.
    void ForgetDecals(const gen::CMapObjGroup* group);

    /// Groups looked at, and the batches found (the log).
    struct DecalCounters
    {
        uint32_t groups = 0, batches = 0, flagged = 0;
        uint32_t waited = 0;   ///< group draws made without the bias while their group waited its turn (DecalsPerFrame)
    };
    /// A frame passed: DecalsPerFrame groups may be looked at in the next.
    void DecalsFrame();
    const DecalCounters& DecalCountersNow();
}
