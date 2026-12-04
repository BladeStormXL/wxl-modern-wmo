// SPDX-License-Identifier: GPL-3.0-or-later
// A map object's interior doodads made only once their group can be seen: within level 1's start of the camera or
// the player (beyond, the interior is dropped at its level or drawn without portals), in MODR order, a budget a frame.

#pragma once

#include "gen/Types.gen.hpp"

#include <cstdint>

namespace wxl_modern_wmo::lod::doodads
{
    void Configure(bool enabled, uint32_t perFrame);
    bool Enabled();

    /// A frame's walk starts: the budget of doodads it may make (unbounded on the loading screen).
    void BeginFrame();

    /// Whether the def group's doodads wait: an interior group (MOGI without 0x48) past level 1's start of both the
    /// camera and the player, off the loading screen.
    bool Deferred(const gen::CMapObj* root, const gen::CMapObjDefGroup* defGroup);

    /// Where CreateRefs resumes an interior group's MODR list and how many it may make now (every one for an exterior
    /// group or when off); `Made` records where it stopped (`done`: the whole list).
    uint32_t Resume(const gen::CMapObj* root, const gen::CMapObjDefGroup* defGroup);
    uint32_t Allowance(const gen::CMapObj* root, const gen::CMapObjDefGroup* defGroup);
    void Made(const gen::CMapObjDefGroup* defGroup, uint32_t next, uint32_t count, bool done);
    void Forget(const gen::CMapObjDefGroup* defGroup);
    void ForgetAll();

    struct Counters
    {
        uint32_t deferredGroups = 0, made = 0, paused = 0;
    };
    const Counters& Now();
}
