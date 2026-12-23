MI64 Level Editor 2.2.0 for Windows
=====================================

A standalone Windows program: no browser, no install, nothing else to download.
Runs on Windows 7, 8, 8.1, 10 and 11.

  MI64 Level Editor.exe           64-bit Windows (most PCs)
  MI64 Level Editor (32-bit).exe  32-bit Windows (older PCs; also works on 64-bit)

1. Extract this folder anywhere (Desktop, Documents...).
2. Double-click "MI64 Level Editor.exe".
3. Click "Choose ROM" and pick your Mission: Impossible (USA) N64 ROM
   (.z64, .n64 or .v64), or drop the ROM file onto the window.
   The editor remembers it next time.

The first time, Windows may say "Windows protected your PC" because the program
isn't signed. Click "More info", then "Run anyway".

Making edits
- Turn on Edit, drag markers, or click a guard or object to Copy or Delete it
  or change its body, held item or type. Scripts shows every level script as
  code with numbers you can change; Text edits dialogue and objectives.
- Scenery and collision: with Edit on, the bar at the top left of the map
  switches between Markers, Scenery and Collision.
  Markers also moves map objects (the orange diamonds, such as doors and
  vehicles the scripts show), and in 3D you can click a model to pick it.
  Scenery: click a building, wall, fence or other piece of the map, then drag
  it, type a position or a turn, Hide it, or Copy it. Floors standing on the
  piece go with it unless you untick that box.
  Collision: the walkable floor areas. Drag a box or its corners, type its
  edges and floor height, Copy it or Delete it.
  Scenery changes apply to every level drawn on that map. They need
  MI64 Recomp 1.0.3 or later.
- Sounds: hear every sound effect and music instrument. Replace one with your
  own WAV, MP3, OGG or FLAC file, change its pitch or loop, or save it as WAV.
- Click "Save edits file" and save level_edits.txt. Copy it to your phone
  (USB cable, Quick Share, or email it to yourself), tap it there and choose
  MI64 Recomp. Copies and deletes need MI64 Recomp 1.0.3 or later; sound edits
  need 1.0.6 or later and take effect the next time the game starts.

3D view: drag to move the map, scroll to zoom toward the pointer, right-drag
(or Shift+drag) to turn and tilt, double-click to zoom in. Keys: WASD or arrows
move, Q/E turn, R/F tilt, +/- zoom, Home fits the map. The buttons at the top
right do the same, and N turns the map back to north.

Your edits are kept in %APPDATA%\MI64 Level Editor\ between runs.

Needs a graphics driver with OpenGL (every Windows PC has one; the 3D view is
slow on PCs without a proper graphics driver installed).

No game data is included: everything is read from the ROM you choose.
Licences for the parts this program is built with are in LICENSES.txt.
