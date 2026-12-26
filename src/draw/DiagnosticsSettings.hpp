// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the draw diagnostics: the pass trace, the draw statistics and the level draw log.

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernWmo") ModernWmoDiagnosticsSettings
{
    /// Diagnostics that cost a little on every batch, off: a level group's draw told once for each root, group and material
    /// (`map object level draw`), on the frames DrawStats measures. Needs DrawStats.
    WXL_SETTING() bool Debug = false;
    /// The log, once a minute (`map object pass`), from every frame: the processor time of the world's map object pass
    /// by part (the client's setup of each group, our level choice, the client's RenderGroup with our draws), and of
    /// the work done once for a group where it is done (transition vertices, buffers, decals,
    /// level files opened), with the batches of the groups drawn for the first
    /// time timed apart (their draw calls, those with a texture the device had yet to make). Some 8 ns a read of the time
    /// stamp counter, six a group. Nothing drawn changes. Followed at once.
    WXL_SETTING() bool PassTrace = true;
    /// A pass longer than this many milliseconds is told at once with its parts and its slowest group (`map object slow
    /// pass`, 40 lines a minute at most): 40 is some four times the pass's 95th centile in a city (a guessed threshold). 0: none.
    /// Needs PassTrace. Followed at once.
    WXL_SETTING(range(0, 1000), step = 5) float SlowPassMs = 40.0f;
    /// The log, once a minute (`map object draws`), from one frame in eight: the groups the colour pass draws, their
    /// file's batches and why each makes no draw, one or two; at each draw what reaches Direct3D (textures, programs,
    /// render states) and what a sort of each group's opaque batches would leave of it; the processor time of each part
    /// of a batch's draw. Nothing drawn changes. Off (by default, a diagnostic: some clock reads a batch on the frames it
    /// measures): not measured. Read at start.
    WXL_SETTING() bool DrawStats = false;
    /// Temporary, to compare two draws of the buildings at one place. On: a renderer that draws the buildings itself (the
    /// wxl.gxbuilding service) is told the map objects of newer clients, their groups and their places, and draws a building once
    /// all its groups in view are ready; the client draws the others. Off: the renderer is told nothing, the client draws them
    /// all. Followed live, both ways; a building with a group read while it was off is told once that group is read again. Off by
    /// default.
    WXL_SETTING() bool BuildingsByRenderer = false;
};
