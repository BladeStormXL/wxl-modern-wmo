// SPDX-License-Identifier: GPL-3.0-or-later
// The horizon's map objects at their coarsest level: each (root, group) on the horizon holds the coarsest level it has
// a file at (the next one down when a level cannot be drawn), given back 1 s after it leaves the horizon.

#pragma once

#include "gen/Types.gen.hpp"

#include <cstdint>

namespace wxl_modern_wmo::lod::horizon
{
    /// The root draws on the horizon by its levels (LOD on and the root has some); else as the client draws it.
    bool Leveled(const gen::CMapObj* root);
    /// The level group (root, group index) draws on the horizon this frame: the coarsest one ready, null while it loads
    /// (or when none can be drawn). Asks for the level on first need.
    gen::CMapObjGroup* Pick(gen::CMapObj* root, uint32_t index);

    /// A frame passed: the groups unlisted for a second give their levels back.
    void Tick(float seconds);
    /// The root goes: its groups forgotten (the store frees their levels).
    void ForgetRoot(const gen::CMapObj* root);
    void Forget();

    struct Counters
    {
        uint64_t frames = 0, levels = 0, bases = 0, loading = 0, read = 0;
        uint32_t mostGroups = 0;      ///< groups drawn in one frame, at most
        uint32_t notDrawable = 0;     ///< levels that could not be drawn, the next one down asked
    };
    Counters& Now();
    /// One horizon pass (CWorldScene::RenderHorizon) drawn: its groups, its time whole and of its groups' draw
    /// (CMapObj::RenderMapObjGroupsColor), in milliseconds; told once a minute ("map object horizon: last minute").
    void NotePass(uint32_t groups, double passMs, double drawMs);
    /// The map's summary line, its counters started again.
    void Summary();
}
