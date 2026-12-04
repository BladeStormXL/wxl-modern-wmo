// SPDX-License-Identifier: GPL-3.0-or-later
// The way a model or a map object group goes from one level to the next, device-free and the same in wxl-modern-m2 and
// wxl-modern-wmo (src/lod/Blend.hpp in both, to the letter but the namespace): the level shown is a number with a
// fraction (2.25: a quarter of level 3's pixels, three quarters of level 2's, lod/Fade.hpp's dither), set by the distance
// across a band below each level's start, as the client fades a doodad out by its distance (alpha = 1 - (distance -
// fadeDistMin) / fadeRange, CWorldScene::AddDoodadDefModelToModelScene, Wow.exe 0x00791CB0), and moved toward it at most
// one level a fade's length, so a jump (a level ready late, a zoom) still fades over time. The distance is taken from
// the point the camera turns round (CWorldScene::camTarget, the target CWorldScene::Update is given, Wow.exe 0x00795400)
// less the camera's distance from it, which the camera turning round that point does not change.

#pragma once

#include <cstdint>

namespace wxl_modern_wmo::lod::blend
{
    inline constexpr uint32_t kMaxLevels = 8;   ///< the base included

    /// The camera's distance from the point it turns round as the levels read it: down at most `fall` and up at most
    /// `rise` yards a second (0: at once), so a camera a wall pulls in and lets out, or a zoom, moves the distance of every
    /// level at that pace and not in one frame.
    float HoldOrbit(float held, float orbit, float seconds, float fall, float rise);

    /// The distance a level is chosen by: `orbit` on and the held orbit within `maxOrbit` (the client's zoom at most), the
    /// distance from the point the camera turns round (`player`) less it (the nearest the camera comes to the object whichever way it turns round the player, the
    /// camera's distance being at least that: the triangle inequality); else (a camera away from the player, or `orbit`
    /// off) the nearer of the camera's and the player's distances. Never below 0.
    float ViewDistance(float player, float camera, float heldOrbit, float maxOrbit, bool orbit);

    /// The width of the band below a level's `start` the level comes in across: the larger of `yards` and `share` x the
    /// start, never wider than the gap to the level below's start (`below`, 0 for level 1), never below 0.
    float BandWidth(float start, float below, float yards, float share);

    /// The level the distance asks for, with its fraction: each level L (1 to levels - 1) adds its share of its band
    /// [start - width, start] (0 below, 1 past its start). A level of no band is a step, kept down to `hysteresis` x its
    /// start once shown (`shown`, the level shown now).
    float Target(const float* starts, const float* widths, uint32_t levels, float distance, float hysteresis, float shown);

    /// The level shown, over the frames.
    struct Shown
    {
        float level = 0.0f;
        int8_t way = 0;        ///< the way it last moved (1 up, -1 down) while between two levels
        bool waiting = false;  ///< its last step was held back by a level not ready
    };

    /// What a frame's step did.
    struct Moved
    {
        bool snapped = false;    ///< taken at once (first sight, or no fade)
        bool started = false;    ///< left a whole level
        bool ended = false;      ///< reached a whole level
        bool reversed = false;   ///< turned round between two levels
        bool timed = false;      ///< held back by the fade's pace (the distance moved faster than a level a fade)
        bool held = false;       ///< held back by a level not ready
        bool cut = false;        ///< a level shown could no longer be drawn: dropped at once
        bool late = false;       ///< a level it waited for came ready: from here it catches up at the fade's pace
        float lateGap = 0.0f;    ///< ... the levels between the level shown and the target then (the jump it makes)
    };

    /// The frame's step toward `target`. `ready` bit L: level L can be drawn (the base always can; a level the shown one
    /// passes through has to be). `rate`: levels a second (1 / the fade's seconds; 0 or less: at once). `snap`: taken at
    /// once whatever the rate (an object not seen just before: nothing on screen to fade from).
    Moved Step(Shown& s, float target, uint32_t ready, float seconds, float rate, bool snap);

    /// What a level shown draws: `lo` alone, or `lo` and `hi` = lo + 1, `mix` the share of `hi`'s pixels. A share under
    /// the dither's first threshold draws `lo` alone, over its last `hi` alone (the same pixels: lod/Fade.hpp keeps none
    /// of the other level then).
    struct Pair
    {
        uint32_t lo = 0, hi = 0;
        float mix = 0.0f;
        bool both = false;
    };
    Pair PairOf(float level);

    /// The levels a step may want held this frame: those the level shown and the target draw or pass through next (bit L).
    uint32_t Needed(float shown, float target);

    /// The levels the distance asks for anywhere within `yards` of `distance` (bit L): asked for before the band reaches
    /// them, so a level is ready when its band starts instead of the level below holding on and then catching up.
    uint32_t Ahead(const float* starts, const float* widths, uint32_t levels, float distance, float yards, float hysteresis, float shown);
}
