<div align="center">

<img src="assets/banner.svg" alt="wxl-modern-wmo" width="100%">

[![License](https://img.shields.io/badge/license-GPLv3-d49a45?style=flat-square&labelColor=0a0a0a)](LICENSE)
![Client](https://img.shields.io/badge/client-3.3.5a%20·%2012340-c9ccd1?style=flat-square&labelColor=0a0a0a)
[![SDK](https://img.shields.io/badge/SDK-1.2-d49a45?style=flat-square&labelColor=0a0a0a)](https://github.com/WarcraftXL/wxl-sdk)

</div>

# wxl-modern-wmo

A WarcraftXL client extension that reads the map objects (`.wmo` files) of newer clients natively, with levels of detail and its own shader programs.

A renderer that draws the buildings itself (the `wxl.gxbuilding` service of the SDK) can draw them in place of the client. This is a test for now, off by default: `BuildingsByRenderer` in the `[ModernWmo]` section of `wxl-modern-wmo.ini`, followed live both ways. Switched on, the renderer is told each root, group (a far level is one) and placement once, and every frame the light, the night's glows and the groups in view, each at the level the client draws. A placed building becomes the renderer's as a whole, in the first frame in which all its groups in view are ready, and stays so; a group of it that comes in view later and is not ready yet is drawn by the client until it is. The client's pass then skips the draw of exactly the groups the renderer draws, and still draws every other. A group in a fade between two levels is drawn by the renderer at the level that has most of its pixels, without the fade. The map object pass alone changes: the shadow maps, the minimap, the liquids, the portals and the models of the rooms are drawn as before. When the renderer refuses a frame, the client draws that frame whole; when the groups skipped are not those handed over five passes in a row, the client draws every building until the next map, and the log says so. What the renderer is told is what the files hold: the first list of vertex colours of a group is copied before the client writes over it, and counted with the extension's memory (`wmo.group.colours`). A group its file marks unreachable (0x80), of which the client draws nothing, is told with its batches as newer clients draw it. A room's far level without an ambient colour of its own is told the one of the group it stands for, read from that group's file when the group is not in memory. A building with a part that cannot be drawn from its file yet (a blended material, a shader without a program), one whose load left no group, and one of the client's own layout, is not told at all. A group whose colours the client had written over before the switch was turned on is not told until it is loaded again: turn it on before entering a map. The log says each minute, and when a map is left, how many placed groups the renderer drew, how many the client drew and why, how many were told, ready and put off, and why others were not told. Switched off or without that service, nothing is told and no colour is copied.

A renderer that lights with lamps (the `wxl.gxlamps` service of the SDK) is told those of the buildings: the lights that the files of newer clients hold, `MNLD` in a root or, in a building without it, `MOLP` in its groups. Each is told once a placement, in the world, with the placement's turn and scale; a light of a doodad set shines where the placement shows that set, and a hidden building has none. The older `MOLT` is left out: its light is in the vertex colours already. The list is worked out again when a building comes, goes, moves, is hidden or shown, or when a group read brings a light of its own, and told before the ground is drawn; of more than 1024 the nearest to the camera are told. A record with a value that cannot be a light is dropped. The log says each minute, and when a map is left, how many lamps stand in the world, how often they were told and the time it took. Without that service, or while it is not available, nothing of this is read or kept.

With clang for mingw-w64 (llvm-mingw) and Ninja, from Linux (tests under wine) or from Git for Windows bash:

```sh
./build.sh --sdk <sdk prefix> --test
```

Documentation: `extensions/wxl-modern-wmo/` in the WarcraftXL documentation.
