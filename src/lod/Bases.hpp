// SPDX-License-Identifier: GPL-3.0-or-later
// The base groups of buildings drawn only at a level, not read: the slot of such a group index holds its level-1
// group (a stand-in the client's walk and sort table read) until a placement of the root comes near again.

#pragma once

#include "gen/Types.gen.hpp"

#include <cstdint>

namespace wxl_modern_wmo::lod::bases
{
    /// The walk's settings: off unless LodBases, LOD on and the default render mode.
    void Configure(bool enabled, float margin);
    bool Active();

    /// A frame's walk starts: which (root, group index) have a placement within reach of the player or the camera.
    /// Made again only once the player or the camera has moved `kReplanYards`, every `kReplanFrames` frames, on the
    /// loading screen and after `Invalidate` (the margin covers the yards in between); `force`: now.
    inline constexpr float kReplanYards = 10.0f;
    inline constexpr uint32_t kReplanFrames = 30;
    void Plan(bool force = false);
    void Invalidate();

    /// What the walk does with a def group inside the area of interest.
    enum class Way : uint8_t
    {
        kBase,       ///< the client's own way (its base read, its barrier)
        kStanding,   ///< drawn through the stand-in in its slot, no base read
        kWaiting,    ///< its level loads: not read, not in the scene yet
    };
    /// `box` is the def group's: inside the client's group area (±150 yd of the player, where it waits for reads) or on
    /// the loading screen, a needed base is given back at once for the client's own read; elsewhere it is read into
    /// its kept object while the stand-in keeps drawing, and swapped back once made (never a hole).
    Way Prepare(gen::CMapObj* root, uint32_t index, const gen::CAaBox& box);

    /// Where a placement stops needing its base: past hysteresis x level 1's start + the margin, from the nearer of the
    /// player and the camera (squared yards).
    float BaseNearSquared(float radius);

    /// The bases freed after `kFreeSeconds` with every placement of their root past the base distance + 2 x the
    /// margin: their def groups' doodads freed and their init and refs to be made again, the group's data freed by the
    /// client's own Clear (vertex buffers, file, BSP, occluders); its level stands in again.
    inline constexpr float kFreeSeconds = 30.0f;
    /// A frame passed (the timers of the bases far away).
    void Age(float seconds);

    /// The slot of a group index given its base object back (its level released).
    void Restore(gen::CMapObj* root, uint32_t index);
    /// The root goes: every slot of it given its base object back first.
    void ForgetRoot(const gen::CMapObj* root);
    void Forget();

    struct Counters
    {
        uint32_t standing = 0, made = 0, restored = 0, refused = 0;
        uint32_t readBehind = 0;   ///< bases read into their kept object behind a stand-in
        uint32_t plans = 0;        ///< plans made (the rest of the frames kept the last)
        uint32_t freed = 0, doodadsFreed = 0;
        uint64_t freedBytes = 0;   ///< the freed groups' files
    };
    const Counters& Now();
}
