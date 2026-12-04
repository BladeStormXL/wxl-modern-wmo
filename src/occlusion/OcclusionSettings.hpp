// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the occlusion of map object groups and its diagnostics.

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernWmo") ModernWmoOcclusionSettings
{
    /// Map object groups surely hidden behind the terrain and the map objects drawn in the frames before are left undrawn
    /// (the depth of those frames read through wxl-modern-scene's wxl.scene.occlusion, moved into the current camera;
    /// without that extension nothing changes): 0 off, 1 counted only (every group drawn, the log says what would be
    /// left out), 2 left undrawn, 3 no group tested: the pass's depth only handed to the scene, for the doodads' occlusion
    /// (wxl-modern-m2 tests against it). A group in a cross-fade, of a game object (it may move) or found seen by the
    /// scene's check not long ago is always drawn. Followed at once. 0 by default: measured in a city, the groups' own
    /// test hides 1 to 8% of them for as much processor time as it saves, and the depth handed to the scene (3) serves the
    /// doodads' occlusion alone, which wxl-modern-m2 only counts by default; set 3 with wxl-modern-m2's Occlusion 2.
    /// Off, nothing of the occlusion runs: no GPU timer of the pass, no depth capture, the log every 60 s.
    WXL_SETTING(range(0, 3), step = 1) int Occlusion = 0;
    /// Interior groups too (the client's portals already leave out most of those that are hidden). Followed at once.
    WXL_SETTING() bool OcclusionInteriors = true;
    /// To see it in game: 2 draws the box of every group left undrawn (red) over the world, 3 the boxes of the groups drawn
    /// again after the scene's check found them seen (green), 4 the boxes of the groups of a placement in view that the
    /// client's portals leave out (yellow) and that a level leaves out (magenta), with ours in red. 0 nothing. Followed at
    /// once.
    WXL_SETTING(range(0, 4), step = 1) int OcclusionDebug = 0;
    /// The log names, once for each group and reason, every group of a placement drawn this frame (or of the one the
    /// camera is in) that is not drawn, and why: outside the view, left out by the client's portals, by a level (LOD), by
    /// the occlusion. Off by default (a diagnostic: one pass in eight, every group of each placement drawn looked at);
    /// on, the camera's clip matrix is made for those passes. Followed at once.
    WXL_SETTING() bool LogUndrawnGroups = false;
};
