MI64 Level Editor 2.2.0 for Windows and Android: source code
================================================

A native program in C++17: SDL2 for the window, input and sound, Dear ImGui
for the interface, OpenGL 1.1 for the map and 3D view. The same code builds the
Windows program (Windows 7, 8, 8.1, 10 and 11, 64-bit and 32-bit) and the
Android app's native library (OpenGL ES 1.1, touch; see ../android-editor).

It reads everything it shows from the player's own Mission: Impossible (USA)
N64 ROM. No game data is in this source.

What's here
  src/core.h, rom.cpp, level.cpp, script.cpp, gfx.cpp, patch.cpp, sound.cpp,
  scenery.cpp      Reading the ROM and writing edits: the same logic as the
                   Android editor's mi64data.js, ported line for line.
                   scenery.cpp reads the map's pieces, its named objects and
                   the walkable-area boxes, and writes their edits.
  src/main.cpp     Startup, window, fonts, main loop.
  src/ui.cpp       Header, 2D map, side panel, scripts, code and text screens.
  src/view3d.cpp   3D view and its camera controls.
  src/sounds_ui.cpp, audio.cpp, decoders.c
                   Sounds screen, playback, and reading WAV/MP3/OGG/FLAC files.
  src/edits.cpp    Edits kept between runs, and the edits file for the game.
  src/scenery_state.cpp, scenery_ui.inc
                   Picking, moving, turning, hiding and copying scenery pieces,
                   map objects and collision boxes (2D map and side panel;
                   the 3D part is in view3d.cpp).
  src/platform.cpp File dialogs (Windows; Android's file picker through Java),
                   settings folder, clipboard, sending edits to MI64 Recomp.
  src/gl_compat.h, render_gles1.cpp
                   Android drawing: the few desktop OpenGL calls the editor uses,
                   done with OpenGL ES 1.1, and Dear ImGui's renderer for it.
  src/fonts.inc    The fonts from res/, built in (tools/make_fonts_inc.py remakes it).
  src/pose.inc     A standing pose (22 bone matrices) used to draw the models.
  res/             Icon, manifest, version info, fonts, and the README.txt and
                   LICENSES.txt that go next to the exe.
  third_party/     Dear ImGui 1.91.5 (MIT), miniz 3.0.2 (MIT), dr_wav, dr_mp3,
                   dr_flac (public domain or MIT-0), stb_vorbis (public domain or MIT).
                   SDL 2.30.9 (zlib) is downloaded by build.sh.
  test/            Tools that check the C++ code reads the ROM exactly like the
                   Android editor does.

Building
  Needs Ubuntu 24.04 (built and tested there), or Ubuntu 24.04 under WSL on
  Windows 10/11:

    sudo apt install g++-mingw-w64-x86-64-posix g++-mingw-w64-i686-posix curl
    ./build.sh win64      ->  build/win64/MI64 Level Editor.exe   (64-bit)
    ./build.sh win32      ->  build/win32/MI64 Level Editor.exe   (32-bit)

  The first build downloads SDL 2.30.9 for MinGW from the SDL project's GitHub
  releases and checks its SHA-256. The exe has everything built in: copy it
  anywhere together with res/README.txt and res/LICENSES.txt.

  To change the fonts, replace the files in res/ and run
  python3 tools/make_fonts_inc.py.

Checking against the Android editor
  ./build.sh test   (needs g++ for Linux: sudo apt install g++)
    build/test/coretest <rom> levels > cpp.txt
    node test/dump.js <Android source>/www <rom> levels > js.txt
    diff cpp.txt js.txt
  Other dumps: gfx, script, sound, scen. "patch <spec file>" dumps the edits
  file made from a list of edits; "scen <spec file>" does the same for scenery
  and collision box edits (lines: map N, piece i dx dy dz turn hide,
  copy i dx dy dz turn, named k x y z heading, lvl PACK,
  boxe i x0 y z0 x1 z1 ramp, boxd i, boxa from x0 y z0 x1 z1 ramp; -1 keeps
  the ramp). The files should be identical.

Licence
  The editor's own code is under the MIT License, Copyright (c) 2026 Muyrec
  (see LICENSE.txt). The third-party parts keep their own licences, listed
  in res/LICENSES.txt.
