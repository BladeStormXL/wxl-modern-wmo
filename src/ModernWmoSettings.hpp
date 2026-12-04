// SPDX-License-Identifier: GPL-3.0-or-later
// What is left to set in wxl-modern-wmo: its master switch, the settings of features not yet validated, and the traces.
// A validated feature has no setting: it is always on and its values are constants (lod/Config.hpp).
// Read once at start: a change takes effect on the next launch.

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernWmo") ModernWmoSettings
{
    /// Read map object files of newer clients natively. Off: the client's own path, everything below is off.
    WXL_SETTING() bool Enabled = true;
    /// Every level's start (lod::kMinimum and lod::kFactor, lod/Config.hpp) times this: under 1 the buildings take their less
    /// detailed levels nearer the camera, with fewer draws; the fade across each level's band stays as it is. 0.5: level 1
    /// from 275 yards (the extension's first default, 300, near), level 2 from 450, level 3 from 600. Followed at once.
    WXL_SETTING(range(0.1, 2), step = 0.05) float LodDistanceScale = 0.5f;
    /// 1: the levels follow the end of the view's fog (wxl-modern-adt's ramp, RetailViewFogStart x the far clip in use,
    /// read from its settings and from World::s_farClip): each level's near term is LodFog1 to LodFog3 x where that
    /// fog starts, in place of lod::kMinimum x LodDistanceScale (the radii's term stays), and no level starts past
    /// it: the coarsest is reached at the latest where the fog begins. 0: the fixed yards. The fade across each level's
    /// band stays as it is. Followed at once; the log gives the levels' starts each time the fog's start moves by 10 yards.
    WXL_SETTING(range(0, 1), step = 1) int LodDistanceMode = 1;
    /// Level 1's near term as a share of where the view's fog starts (LodDistanceMode 1). 0.62: 304 yards at 490 (700 x
    /// 0.7), past the 275 yards found too near the camera in game, just before level 2. The value is guessed. Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float LodFog1 = 0.62f;
    /// Level 2's, the same way (no earlier than level 1): 0.69, 338 yards at 490, a fifth before the 421 found too late
    /// in game. The value is guessed. Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float LodFog2 = 0.69f;
    /// Level 3's, the same way (no earlier than level 2): 1, the coarsest level where the fog starts. Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float LodFog3 = 1.0f;
    /// LOD groups resident at most (megabytes); past it no further level loads and the base draws.
    WXL_SETTING(range(0, 4096), step = 32) int LodMemoryMB = 256;
    /// The base groups of a building whose every placement is drawn at a level are not read; a placement within
    /// hysteresis x level 1's start + LodBaseMargin of the player or the camera has them read.
    WXL_SETTING() bool LodBases = false;
    /// How far before a placement reaches its base distance its base is read (yards).
    WXL_SETTING(range(0, 1000), step = 10) float LodBaseMargin = 100.0f;
    /// An interior group's doodads made only once it is within level 1's start of the player or the camera (beyond,
    /// the interior is not drawn at its level), in their file's order, LodDoodadsPerFrame a frame.
    WXL_SETTING() bool LodInteriorDoodads = false;
    /// The interior doodads made a frame at most (every one on the loading screen).
    WXL_SETTING(range(1, 4096), step = 16) int LodDoodadsPerFrame = 64;
    /// The level files opened a frame at most (0.2 to 0.4 ms each: found in the archives, their buffer, their read
    /// queued): a turn of the camera or a new district asks for a hundred at once. A level past it is asked again the
    /// next frame, the level shown held until then (they are asked lod::kPreloadYards ahead). 6 is a guess. 0: no limit.
    /// Followed at once; the line "map object LOD levels" counts the askings put off.
    WXL_SETTING(range(0, 256), step = 1) int LodOpensPerFrame = 6;
    /// A level file's open that waits (past 1 ms: the archives are busy with the loader's reads, as on entering the world
    /// or a new district, where each open on the draw's thread waits 4 to 7 ms) puts the next ones off this many
    /// milliseconds: the levels come a little later, the draw does not wait on each file in turn. 250 is a guess. 0: none.
    /// Followed at once; the line "map object LOD levels" counts the opens that waited and the askings put off.
    WXL_SETTING(range(0, 2000), step = 50) int LodOpenBackoffMs = 250;
    /// A level no placement holds any more (out of the view for a second, or its distance left) stays resident this many
    /// seconds before it is freed: measured on foot in a city, 90% of the level files opened had been freed less than
    /// 30 seconds before (a turn of the camera and back), each read, made and filled again. 60 is a guess; the client's own
    /// 10 seconds before. Past LodMemoryMB the levels no one holds are freed first, the longest idle first. Followed at
    /// once.
    WXL_SETTING(range(0, 600), step = 5) float LodKeepSeconds = 60.0f;
    /// The batches of a map object group that lie on another batch's surface (a crack or stain laid a hair over a floor, two
    /// floor layers a centimetre apart, found from the group's geometry when it is first drawn: flat triangles within 2 cm of
    /// another batch's, same normal) are drawn with this constant depth bias, toward the camera, in D3D units of the 24-bit
    /// depth range (3e-7 is about 5 steps: a millimetre at 100 yards, a hair nearer). Without it they flicker, show lines or
    /// appear and vanish with the camera's slightest move (z-fighting). 0: none.
    WXL_SETTING(range(0, 0.00001), step = 0.0000001) float DecalDepthBias = 0.0000003f;
    /// And this slope-scaled bias (D3DRS_SLOPESCALEDEPTHBIAS: that many times the triangle's depth slope), which keeps the
    /// offset a pixel's worth at grazing angles where the constant one is not enough. 0: none. Needs DecalDepthBias.
    WXL_SETTING(range(0, 4), step = 0.1) float DecalSlopeBias = 1.0f;
    /// The groups whose geometry is read for such batches a frame at most (2 to 5 ms for a large group, at its first
    /// draw): a new district no longer reads sixteen in one frame. A group waiting its turn is drawn without the bias
    /// until then (a few frames: its decals may flicker that long). 2 is a guess. 0: every group at its first draw.
    /// Followed at once.
    WXL_SETTING(range(0, 64), step = 1) int DecalsPerFrame = 2;
    /// Diagnostics that cost a little on every batch, off: a level group's draw told once for each root, group and material
    /// (`map object level draw`), on the frames DrawStats measures. Needs DrawStats.
    WXL_SETTING() bool Debug = false;
    /// A draw of a group none of whose batches is left to draw (all drawn already this frame through another portal, or
    /// outside the view: the batch cull, the client's own test) is given back before the group's buffers, and states
    /// are set: the batch tests read the frustum alone and are made first. Off: the buffers and states set, then
    /// no batch drawn, as the client does. Nothing drawn changes. Followed at once; the line "batch cull" counts them.
    WXL_SETTING() bool SkipEmptyGroups = true;
    /// The log, once a minute (`map object pass`), from every frame: the processor time of the world's map object pass
    /// by part (the client's setup of each group, our level choice, the occlusion, the client's RenderGroup with our
    /// draws), and of the work done once for a group where it is done (transition vertices, buffers, batch boxes, decals,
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
    /// A newer material whose first texture the file leaves at 0 gets the client's green placeholder from CreateMaterial
    /// (createcrappygreentexture.blp); at each draw of the colour pass a stage still holding it for a newer material is
    /// emptied (it reads at most an environment map there, which then adds nothing), and the
    /// draw is logged once for each root and material. Off: logged only.
    WXL_SETTING() bool GreenGuard = true;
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
    /// Inside a map object with no minimap tile around the player (no tile named for its groups in the minimap translate
    /// tables), the minimap is drawn black: the client's indoor minimap is its render target cleared to black with the
    /// tiles drawn over it (CGMinimapFrame::MinimapTextureCallback 0x00581CD0), so with no tile it is meant black, yet
    /// nothing showed in Direct3D 9 and noise in the GX switch. A solid black texture is drawn in place of that target,
    /// masked and turned as the client draws its own. Off: the client's render target as it is. The log tells each map
    /// object and area group entered, with how many times the client wrote its target (`minimap inside a map object`).
    /// Read at start.
    WXL_SETTING() bool MinimapBlackInside = true;
};
