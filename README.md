<div align="center">

# wxl-modern-wmo

[![License](https://img.shields.io/badge/license-GPLv3-d49a45?style=flat-square&labelColor=0a0a0a)](LICENSE)
[![Client](https://img.shields.io/badge/client-3.3.5a%20·%2012340-c9ccd1?style=flat-square&labelColor=0a0a0a)](#-install)
[![SDK](https://img.shields.io/badge/SDK-1.2-d49a45?style=flat-square&labelColor=0a0a0a)](https://github.com/WarcraftXL/wxl-sdk)
[![Services](https://img.shields.io/badge/services-1-c9ccd1?style=flat-square&labelColor=0a0a0a)](#%EF%B8%8F-for-developers)

[Install](#-install) · [Settings](#%EF%B8%8F-settings) · [For developers](#%EF%B8%8F-for-developers) · [Build](#-build-from-source)

</div>

---

## ✨ What it does

wxl-modern-wmo is a [WarcraftXL](https://github.com/WarcraftXL/wxl-core) extension that lets the 3.3.5a client load the
map objects (`.wmo`) of newer clients natively. The client's own loading and drawing functions are replaced by
versions that read the newer chunks themselves: no file is converted, on disk or in memory.

- **Roots and groups.** Roots with FileDataID groups, textures and doodads; groups with wide polys, more texture
  coordinate sets and wide batch materials; the chunks those files add.
- **Collision and queries.** The client's BSP queries (collision, rays, links) read the wide faces and test leaves
  past the client's 8,192-face cap.
- **Liquids.** A newer group's liquid is drawn and queried with the type its file gives.
- **Lighting.** A newer root's ambient colours and its interior doodads' lighting, as newer clients light them.
- **Newer shaders.** Shader ids 7 to 9, 11 to 13, 15, 17 to 21 and 23 are drawn by this extension's own programs,
  compiled when the game starts; the others, and any id whose program could not be made, by the client's stock map object
  shader family nearest their form (below).
- **Levels of detail.** A newer root's LOD groups drawn in place of a far placement's base groups, and the horizon
  drawn past the client's 256 groups.
- **Occlusion.** Groups surely hidden behind the terrain and the map objects drawn in the frames before are left
  undrawn, through the `wxl.scene.occlusion` service of [wxl-modern-scene](https://github.com/WarcraftXL/wxl-modern-scene)
  (below); without it nothing changes.

The rendering is Direct3D 9 only, through the client's own device.

## 📦 Install

1. Install [WarcraftXL](https://github.com/WarcraftXL/wxl-core#-install).
2. Copy the `wxl-modern-wmo` folder (`wxl-modern-wmo.dll` and `wxl.json`) into `Extensions\`, next to `Wow.exe`.
3. Start the game.

Names by FileDataID come from the `wxl.fdid` service of wxl-db2; without it, files named by id take `fdid\<id>` names
and are left out when absent.

```
World of Warcraft\
├── Wow.exe
├── WarcraftXL.dll
└── Extensions\
    └── wxl-modern-wmo\
        ├── wxl-modern-wmo.dll
        └── wxl.json
```

## ⚙️ Settings

| Key | Default | What |
|---|---|---|
| `Enabled` | `true` | read map object files of newer clients natively; off: the client's own path, every other setting is off |
| `LodDistanceScale` | `0.5` | every level's start (the minimums and radius factors, constants in `lod/Config.hpp`) times this, followed at once (`/wxl set`): under 1 the buildings take their less detailed levels nearer the camera, with fewer draws, the fade across each level's band unchanged; 0.5 puts level 1 at 275 yards (near the first default, 300), level 2 at 450, level 3 at 600; the log's `map object draws, levels` line gives the share of group draws at each level and the colour pass's draws |
| `LodDistanceMode`, `LodFog1` to `LodFog3` | `1`, `0.62`, `0.69`, `1` | 1: the levels follow the end of the view's fog (where the scene's fog state, `wxl.scene.fog`, starts it; without it, `World::s_farClip` x 0.7): each level's near term is its share of where that fog starts, in place of `LodMin` x `LodDistanceScale` (the radii's term stays), and no level starts past it, so the coarsest is reached where the fog begins at the latest; at 700 yards and 0.7, 304 / 338 / 490 yards (level 1 past the 275 found too near, level 2 a fifth before the 421 found too late); 0: the fixed yards; followed at once, the log gives the starts when the fog's start moves by 10 yards |
| `LodMemoryMB` | `256` | LOD groups resident at most; past it no further level loads and the base draws |
| `LodBases` | `false` | the base groups of a building whose every placement is drawn at a level are not read (its level 1 stands in for them); they are read once a placement comes within hysteresis x level 1's start + `LodBaseMargin` of the player or the camera; groups with liquid or without a level-1 file are always read (needs `Lod`) |
| `LodBaseMargin` | `100` | yards before that distance the base is read; a base read whose every placement stays past that distance + 2 x the margin for 30 s is freed (its doodads too), its level standing in again |
| `LodInteriorDoodads` | `false` | an interior group's doodads are made only once it is within level 1's start of the player or the camera (beyond, the interior is not drawn at its level), in their file's order, `LodDoodadsPerFrame` a frame (every one on the loading screen; needs `Lod`) |
| `LodDoodadsPerFrame` | `64` | interior doodads made a frame at most |
| `SkipEmptyGroups` | `true` | a draw of a group none of whose batches is left to draw (all drawn already this frame through another portal, or outside the view) is given back before the group's buffers, states and lights are set: the batch tests read the frustum alone and are made first; off: the client's order (buffers, states and lights set, then no batch drawn); nothing drawn changes; followed at once; the line `batch cull` counts them |
| `PassTrace` | `true` | the log's `map object pass` line once a minute, from every frame: the processor time of the world's map object pass by part (the client's setup of each group, our level choice, the occlusion, the client's `RenderGroup` with our draws) and of the work done once for a group where it is done (transition vertices, buffers, batch boxes, decals, level files opened), the batches of the groups drawn for the first time timed apart (their draw calls, those with a texture the device had yet to make); six reads of the time stamp counter a group; nothing drawn changes; followed at once |
| `SlowPassMs` | `40` | a pass longer than this many milliseconds is told at once with its parts and its slowest group (`map object slow pass`, 40 lines a minute at most); 40 is some four times the pass's 95th centile in a city (a guess); 0: none; needs `PassTrace`; followed at once |
| `DecalsPerFrame` | `2` | the groups whose geometry is read a frame at most for batches lying on another's surface (2 to 5 ms for a large group, at its first draw); a group waiting its turn is drawn without the depth bias until then (a few frames); 2 is a guessed value; 0: every group at its first draw; followed at once |
| `LodOpensPerFrame` | `6` | the level files opened a frame at most (0.2 to 0.4 ms each); a level past it is asked again the next frame, the level shown held until then; 6 is a guessed value; 0: no limit; followed at once; the line `map object LOD levels` counts the askings put off and the levels freed and opened again |
| `LodOpenBackoffMs` | `250` | a level file's open that waits (past 1 ms: the archives busy with the loader's reads, as on entering the world, where each open waits 4 to 7 ms) puts the next ones off this many milliseconds; 250 is a guessed value; 0: none; followed at once; the line `map object LOD levels` counts the opens that waited and the askings put off |
| `LodKeepSeconds` | `60` | a level no placement holds any more stays resident this many seconds before it is freed (on foot in a city 90% of the level files opened had been freed less than 30 s before); past `LodMemoryMB` the levels no one holds are freed first, the longest idle first; 60 is a guessed value (the client's own 10 s before); followed at once |
| `DrawStats` | `false` | from one frame in eight, the log's `map object draws` lines once a minute: the groups the colour pass draws, their file's batches and why each makes no draw (drawn already, the client's box test, the batch cull, no texture yet, the cross-fade's other level), a transition batch's two passes; at each draw what reaches Direct3D (SetTexture, program changes, the client's other render states, read from its application and hardware states before its sync) and what a sort of each group's opaque batches by program and textures would leave of it; the processor time of the client's states, the draw call, the batch tests and the rest of the group, and a draw call's time by the SetTexture it makes; nothing drawn changes |
| `Debug` | `false` | diagnostics that cost a little on a batch: the level draw log of the green placeholder watch (see `GreenGuard`); read at start |
| `GreenGuard` | `true` | a newer material whose first texture the file leaves at 0 gets the client's green placeholder (createcrappygreentexture.blp) from CreateMaterial; at each draw of the colour pass a stage still holding it for a newer material is emptied (it reads an environment map there at most, which then adds nothing), and the draw is logged once for each root and material (file, group, base or level, the cross-fade's role, the shaders); off: logged only; with `Debug`, one line `map object level draw:` for each level group and material (its stages' textures) |
| `Layer23FadeTint` | `0.5843` | the grey (0 to 1) the four-layer shader (23) fades its layers to by the second colour's alpha (MOC2); retail's value is not known, 0.5843 is the diffuse colour of the shader 23 materials seen, 0 would darken the layers; followed at once |
| `Occlusion` | `0` | groups surely hidden behind what was drawn of the terrain and the map objects in the frames before: 0 drawn as the client draws them, 1 counted only (every group drawn, the log says what would be left out), 2 left undrawn, 3 no group tested, the pass's depth only handed to the scene for the doodads' occlusion (wxl-modern-m2); a group in a cross-fade, of a game object (it may move), or found seen by the scene's check not long ago is always drawn (needs wxl-modern-scene; followed at once); 0 by default: measured in a city, the groups' own test hides 1 to 8% of them for as much processor time as it saves, and the depth handed to the scene (3) serves the doodads' occlusion alone, which wxl-modern-m2 only counts by default: set 3 with wxl-modern-m2's `Occlusion` 2 |
| `OcclusionInteriors` | `true` | interior groups too (the client's portals already leave out most hidden ones; followed at once) |
| `OcclusionDebug` | `0` | 2: the box of every group left undrawn drawn in red over the world; 3: the boxes of the groups drawn again after the scene's check found them seen, in green; 4: the groups of a placement in view that the client's portals leave out (yellow), that a level leaves out (magenta), and ours (red) (followed at once) |
| `LogUndrawnGroups` | `false` | the log names, once per group and reason, each group of a placement drawn this frame (or of the one the camera is in) that is not drawn, and why: `map object group not drawn: <wmo> group <n> '<name>' (...): outside the view / left out by the client's portals / by its level of detail / by the occlusion` (followed at once) |
| `MinimapBlackInside` | `true` | inside a map object with no minimap tile around the player (no tile named for its groups in the minimap translate tables), the minimap is drawn black, as the client means it (its indoor render target is cleared to black, the tiles drawn over it: `CGMinimapFrame::MinimapTextureCallback` 0x00581CD0), where nothing showed in Direct3D 9 and noise in the GX switch: a solid black texture (`TextureCreateSolid`) drawn in place of that target by `CGMinimapFrame::RenderInside`, masked and turned as the client's; with tiles, the client's own; the log's `minimap inside a map object` line tells each map object and area group entered, with how many times the client wrote its target; read at start |

A feature the owner has validated has no setting: it is always on. These were settings once and are gone from the ini:
the native readers (roots, groups, materials, doodads and their lighting, skybox, ambient, outdoor gate, scale, wide polys,
large leaves, liquids), the newer shaders' programs, LOD and its drop of interiors and orbit distance, split groups and
their cull, the shadow merge, the batch cull, blended batches last and the level textures that are not a power of two. The LOD values are constants in `src/lod/Config.hpp`, frozen at the values installed on 2026-11-13: levels start
at max(550, 900, 1200 yards; 20, 36, 48 radii), hysteresis 0.85, a cross-fade of 0.6 s over a band of 40 yards or 0.1 of the
start, an orbit falling and rising at 8.33 yards a second up to 50 yards, 0.3 s unseen to take a level at once, a level
asked 60 yards ahead.

A change takes effect on the next launch, but for the occlusion's three.

### Occlusion

The client leaves out a group outside the view (frustum) and an interior group no portal leads to; nothing else. The
occlusion asks wxl-modern-scene's `wxl.scene.occlusion` about each group the client's map object pass
(`CWorldScene::RenderMapObjDefGroups`) is about to draw:

- before the pass, the camera of the frame (the device's view, the camera's position taken off as the client's world
  matrices do, the projection) builds the frame's occlusion from the depth taken frames before;
- each group is tested by its def group's box (with its level group's box, and the box of the level going out in a
  cross-fade), a quarter of a yard wider; it is left undrawn only when it is surely hidden and nothing keeps it: in a
  cross-fade between two levels (only the level holding most of the share draws), a game object's placement (it may move), an
  interior group with `OcclusionInteriors` off, or a group the scene's check found seen less than 120 frames ago;
- after the pass, the depth holds the terrain and the map objects of the frame, and nothing that moves (the models are
  drawn after): it is taken for the frames to come. The game objects' groups and the groups with blended batches (seen
  through: the client writes their depth as any other's) are left out of it.

Every 15 seconds of world (every 60 with `Occlusion` 0, and at the end) the log says what it did:

```
map object occlusion (the last seconds, 15 s, 900 frames; groups left undrawn): groups drawn by the client's pass 139.0 a frame
(exterior groups in the scene's list ..., in its render list after the frustum and the portals ...; antiportal segments ...;
groups with blended batches, left out of the occluders, ...); hidden ... a frame, ... of ... batches a frame; drawn because: seen
..., in a cross-fade ..., moving ..., interior ..., found seen not long ago ..., nothing known ... (... of the frames with an occlusion)
map object occlusion (the last seconds): the pass takes ... ms of CPU a frame, of it the occlusion ... us (the scene's build ... us,
its capture ... us); GPU time of the pass ... ms (... readings); snapshot age ... frames, readbacks pending ..., queries pending ...;
hidden boxes checked ..., found seen ... (misses handed back ...); the scene's status 5
```

The pass's CPU time is measured whatever `Occlusion` says: set it to 0, then to 2, to compare. With `Occlusion` 0
nothing of the occlusion runs: a group's draw reads nothing for it (no box, no clock), the pass has no GPU timer (its
time reads "not measured") and no depth is captured for the scene; the client's two lists of the line above are
counted one pass in eight, and, one pass in eight, `LogUndrawnGroups` names the groups not drawn when it is on.

The horizon's pass (`CWorldScene::RenderHorizon`) is told once a minute:

```
map object horizon: last minute: ... passes, ... groups a pass (... at most), ... passes with a group to draw; the pass
takes ... ms (worst ...), of it the groups' draw ... ms; ... groups live on the horizon (held at their coarsest level)
```

### Newer shader ids

The client draws map objects with its shaders 0 to 6. A newer file's ids 7 to 23 are first mapped, when its materials
are made, to the stock family nearest their form, and the file's id stays beside the root: the two-layer ones (8, 15, 18,
19, 20) to the client's composite on the unified path (its diffuse on the classic one), 13 to the composite (its opaque
on the classic path), the environment metal ones (7, 11, 12, 17) to env metal, the rest (9, 10, 14, 16, 21, 22, 23) to
diffuse.

This extension's own map object programs (`programs/MapObj*.hlsl`) then draw the ids it has a form for, over the client's
choice for the batch (its permutation, alpha reference, lighting, fog and shadows stay the client's):

| Program | Shader ids |
|---|---|
| vertex, one for each coordinate kind | `COMP` 9, 13, 15, 19; `T1_ENV_T2` 11, 12, 17; `COMP_REFL` 7; `COMP_TERRAIN` 8; `COMP_ALPHA` 18, 20; `T1_LOD` 21; `FOUR` 23 |
| pixel, one for each id | 7, 8, 9, 11, 12, 13, 15, 17, 18, 19, 20, 21, 23 |
| pixel, cross-fade variant | the same, and the client's own 0, 3, 4, 5, 6 |

Ids 10, 14 (window effects), 16 (the client's diffuse form) and 22 (parallax) have no program and keep their stock family.
Each program is made in the client's permutations (90 vertex, 16 pixel).

The HLSL is embedded in the DLL as text and compiled to shader model 3.0 when the extension starts (before the client
makes its device), through `d3dcompiler_47.dll`; the core's progress window shows the work when something has to compile.
The bytecode is kept in `Cache\wxl-modern-wmo\` under the client's folder, a file for each program named by the hash of
its source, entry, profile and macros: the next starts read the files and compile nothing, and a damaged or outdated file
is compiled again. A program that does not compile, or no `d3dcompiler_47.dll`, is logged once with the reason and the
stock family keeps drawing the ids it serves; the game goes on.

A cross-fade between two LOD levels draws both levels with the fade variants of the programs, each keeping its share of
the pixels (a 4x4 ordered threshold against the mix) when every variant is made; otherwise it draws whole the level
holding most of the share (the entering one from half the fade on), with no per-pixel dither.

## 🛠️ For developers

| | |
|---|---|
| Services | publishes `wxl.wmo.horizon` version 1 ([WmoHorizonApi.h](src/api/WmoHorizonApi.h), [WmoHorizon.hpp](src/api/WmoHorizon.hpp)); consumes `wxl.fdid` of wxl-db2 (names by FileDataID) and, optional, `wxl.scene.occlusion` and `wxl.scene.fog` (where the view's fog starts, for the levels) of wxl-modern-scene; the three service headers are the SDK's (`wxl/Fdid.hpp`, `wxl/SceneOcclusion.hpp`, `wxl/SceneFog.hpp`) |
| Events | `OnWmoRootLoad`, `OnWmoGroupLoad` (every root and group with its buffer read, before its chunks are walked) |
| Hooks and patches | the client's map object loading, query and draw functions replaced (`src/native/`); `CWorldScene::RenderMapObjDefGroups` and `CWorldView::AddOccluder` observed for the occlusion (`src/occlusion/`); `CGMinimapFrame::RenderInside` and `CGMinimapFrame::MinimapTextureCallback` observed for the black minimap inside a map object without tiles (`src/minimap/Inside.cpp`); the list is in `src/native/Install.cpp` |
| Permissions | `low_level` |
| Load stage | `engine` (the default) |

The horizon (map objects past the far clip) is drawn by this extension: every listed group, where the client holds
256, a root with LOD levels at its coarsest level (its base groups not read), the others as the client draws them.
`wxl.wmo.horizon` lets an extension add map objects to the horizon list (`maxGroups` 0: no bound).

```
src/
├── Module.cpp       the extension entry
├── format/          the readers: one handler per chunk id, file kind and version (v17/), the chunk walk (no client code)
├── gen/             generated baselines of the client functions this extension replaces (held to Wow.exe 12340)
├── native/          the replacements, each started from its baseline (a `// baseline:` line, checked by ctest), and the installer
├── bind/            what the replacements keep beside the client: a newer root's FileDataID tables, materials, names
├── limits/          the client's limits a newer file meets (the stock family of each newer shader id)
├── draw/            the colour pass's helpers: batch cull, decals, green placeholder watch, statistics, pass trace, our map object programs (families, compile, cache, device)
├── lod/             levels of detail and the horizon
├── occlusion/       the groups the scene's occlusion leaves undrawn: the rule (no client), the pass, the counters
├── minimap/         the minimap drawn black inside a map object with no tile
└── api/             the published service headers

Each module reads its own settings, a struct in its own header (`native/NativeSettings.hpp`, `lod/LodSettings.hpp`,
`draw/DrawSettings.hpp`, `draw/DiagnosticsSettings.hpp`, `occlusion/OcclusionSettings.hpp`,
`minimap/MinimapSettings.hpp`), all in the one `ModernWmo` section of the ini. A module includes only the modules below it
(`bind`, then `lod`, then `draw` and `occlusion`); `native/Install.cpp` and `Module.cpp` are the only code that reaches them
all, and the only code that sets what the readers and the draw switch on.
programs/            the map object programs (HLSL), embedded in the DLL and compiled at start
tests/               readers, baselines against Wow.exe, draws
```

### Programs

`programs/MapObj*.hlsl` are the map object programs (vs_3_0 / ps_3_0) of the newer shader ids. The build embeds them as
text (`wxl_embed_text`); no shader compiler runs at build time.

## ⚡ Build from source

An x86 (Win32) DLL, against an installed [WarcraftXL SDK](https://github.com/WarcraftXL/wxl-sdk) 1.2
(`find_package(WarcraftXL 1.2)`); the format, memory and corpus headers ship in the SDK:

```sh
cmake -S . -B build -G "Visual Studio 18 2026" -A Win32 -DCMAKE_PREFIX_PATH="<sdk prefix>"
cmake --build build --config Release
ctest --test-dir build -C Release
```

On Linux, `./build.sh` builds with llvm-mingw (`--sdk <prefix>` names the SDK, `--test` runs ctest under wine,
`--config`, `--clean`; `./build.sh --help` lists them).

The tests, declared in `tests/CMakeLists.txt`:

- `wxl-modern-wmo-load` loads the DLL in the SDK's fake host and checks what it publishes;
- `wxl-modern-wmo-readers` runs the readers on made-up files; `wxl-modern-wmo-corpus` on every `.wmo` of the folders
  in `WXL_CORPUS_DIR` (separated by `;`: each chunk must have a named handler and fit its layout);
- `wxl-modern-wmo-baseline` checks that the replaced functions still start from the client's own;
- `wxl-modern-wmo-programs` compiles every program of every family through the SDK's helper, checks the cache on disk and
  the shader ids each family covers (skipped, 77, without `d3dcompiler_47.dll`);
- the stock tests need `WXL_WOW_EXE` (a stock `Wow.exe` 12340, `Wow.exe.orig`): `wxl-modern-wmo-stock` and
  `wxl-modern-wmo-native` run the baselines and the native functions beside Wow.exe's own (with `WXL_STOCK_WMO`, a
  folder of the client's own map object files, every stock root and group too), `wxl-modern-wmo-draw` the classic
  interior and unified draws and a newer root drawn by the stock families and by our programs (compiled by the test),
  `wxl-modern-wmo-placement-scale` a
  placement's scale through Wow.exe's own code;
- `wxl-modern-wmo-retail-corpus` (`WXL_CORPUS_DIR`, `WXL_LISTFILE`) loads every root and its groups through the native
  functions and runs Wow.exe's BSP ray query over each group made;
- `wxl-modern-wmo-lod-select` the LOD level rule (the level shown, `wxl/lod/Blend.hpp`, is
  checked by the SDK's `wxl-lod-blend-check`); `wxl-modern-wmo-horizon-service` the horizon service between two
  extensions in a fake core (`WXL_ADT_DLL`: the terrain extension's DLL);
- `wxl-modern-wmo-occlusion-decide` which groups the occlusion may leave undrawn: the verdict over every state of a
  group, the misses kept drawn and forgotten, a group's world box under a placement, the client's camera.
