// SPDX-License-Identifier: GPL-3.0-or-later
// The horizon's map objects at their coarsest level: each (root, group) on the horizon holds the coarsest level it has
// a file at (the next one down when a level cannot be drawn), given back 1 s after it leaves the horizon.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_wmo::lod::horizon
{
    /// The root draws on the horizon by its levels (LOD on and the root has some); else as the client draws it.
    bool Leveled(const client::CMapObj* root);
    /// The level group (root, group index) draws on the horizon this frame: the coarsest one ready, null while it loads
    /// (or when none can be drawn). Asks for the level on first need.
    client::CMapObjGroup* Pick(client::CMapObj* root, uint32_t index);

    /// A frame passed: the groups unlisted for a second give their levels back.
    void Tick(float seconds);
    /// The root goes: its groups forgotten (the store frees their levels).
    void ForgetRoot(const client::CMapObj* root);
    void Forget();

    /// The most groups the horizon drew in one frame.
    struct Counters
    {
        uint32_t mostGroups = 0;
    };
    Counters& Now();
}
