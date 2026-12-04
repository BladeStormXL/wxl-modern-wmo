# Modern WMO

Buildings and other world objects from newer versions of the game load and draw in your 3.3.5a client as they were made.
The extension reads the newer files directly: nothing is converted, and your files stay as they are.

- **Newer buildings load.** Cities, dungeons and other map objects made for later clients load and draw, with their
  collision, liquids and lighting.
- **Far buildings are simpler.** A building seen from a distance is drawn from its simpler version, faded in and out
  as you approach, so cities cost less to draw. The far horizon is not cut off at the client's old limit.
- **Hidden buildings are skipped.** With wxl-modern-scene installed, buildings hidden behind the terrain and other
  buildings are not drawn. This is off by default.
- **Newer materials look right.** Metal, glass, glowing and layered surfaces are drawn with their own shaders. They
  are compiled the first time you start the game, which can take a moment, and kept for the next starts.
- **Smaller fixes.** Rooms with open sides show the outside again, rooms cut in pieces draw whole, scaled buildings are
  lit correctly, and the minimap inside a building without map tiles is black instead of broken.

## Works with

- wxl-db2 supplies the file names that newer files use. Without it, only files stored under their numbered names are
  found.
- wxl-modern-scene adds the occlusion and tells the extension where the fog starts.

## Requirements

WarcraftXL on a 3.3.5a client, build 12340. A Direct3D 9 renderer. The shader compiler `d3dcompiler_47.dll` for the
first start; if it is missing, the client's own shaders draw the newer materials.

Every setting is in the `ModernWmo` section and is described in the documentation.
