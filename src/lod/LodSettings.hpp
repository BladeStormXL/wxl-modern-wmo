// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the map object LOD levels. Those marked followed at once are read again as they change; the rest are read at
// start. A validated feature has no setting: it is always on and its values are constants (lod/Config.hpp).

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernWmo") ModernWmoLodSettings
{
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
};
