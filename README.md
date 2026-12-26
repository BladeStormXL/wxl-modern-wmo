<div align="center">

<img src="assets/banner.svg" alt="wxl-modern-wmo" width="100%">

[![License](https://img.shields.io/badge/license-GPLv3-d49a45?style=flat-square&labelColor=0a0a0a)](LICENSE)
![Client](https://img.shields.io/badge/client-3.3.5a%20·%2012340-c9ccd1?style=flat-square&labelColor=0a0a0a)
[![SDK](https://img.shields.io/badge/SDK-1.2-d49a45?style=flat-square&labelColor=0a0a0a)](https://github.com/WarcraftXL/wxl-sdk)

</div>

# wxl-modern-wmo

A WarcraftXL client extension that reads the map objects (`.wmo` files) of newer clients natively, with levels of detail and its own shader programs.

A renderer that draws the buildings itself (the `wxl.gxbuilding` service of the SDK) can be told of them. This is a test for now, off by default: `BuildingsByRenderer` in the `[ModernWmo]` section of `wxl-modern-wmo.ini`, followed live both ways. Switched on, the renderer is told each root, group (a far level is one) and placement once, and every frame the light, the night's glows and the groups in view, each at the level the client draws. It is not asked to draw any of them yet: the client draws them all, and only the log changes. What the renderer is told is what the files hold: the first list of vertex colours of a group is copied before the client writes over it, and counted with the extension's memory (`wmo.group.colours`). A building with a part that cannot be drawn from its file yet (a blended material, a shader without a program), and one of the client's own layout, is not told at all. A group whose colours the client had written over before the switch was turned on is not told until it is loaded again: turn it on before entering a map. The log says each minute, and when a map is left, how many were told, ready, in view and put off, and why others were not told. Switched off or without that service, nothing is told and no colour is copied.

With clang for mingw-w64 (llvm-mingw) and Ninja, from Linux (tests under wine) or from Git for Windows bash:

```sh
./build.sh --sdk <sdk prefix> --test
```

Documentation: `extensions/wxl-modern-wmo/` in the WarcraftXL documentation.
