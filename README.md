# Mission-impossible-64-level-editor

An all-in-one editor for **Mission: Impossible** on the Nintendo 64 (USA version), for Windows and Android.

- **Levels:** a 2D map and a textured 3D view of every level, with the real models for guards, doors and crates. You can move, copy and delete guards and objects, and change their body, held item or type.
- **Scenery and collision:** move, turn, hide or copy buildings, walls, fences and other map pieces; move map objects such as doors and vehicles (or click their models in 3D); and change the collision boxes (the walkable floors). Floors on a piece move with it.
- **Scripts:** every level script shown as code, with numbers you can change.
- **Text:** edit dialogue and mission objectives.
- **Sounds:** play every sound effect and music instrument. You can replace them with your own WAV, MP3, OGG or FLAC files, change pitch and looping, or save them as WAV.

Edits are saved as one `level_edits.txt` file, which the MI64 Recomp Android app applies when a level loads.

## Download

Ready-to-use builds are in the [`downloads/`](downloads/) folder. Open a file there and tap the download button.

- **Windows 2.2.0:** [MI64-Level-Editor-Windows-2.2.0.zip](downloads/MI64-Level-Editor-Windows-2.2.0.zip). Works on Windows 7 to 11 and includes 64-bit and 32-bit exes. Extract it and run `MI64 Level Editor.exe`. If Windows says it protected your PC, choose **More info**, then **Run anyway**, because the program isn't signed.
- **Android 2.2.0:** [MI64-Level-Editor-Android-2.2.0.apk](downloads/MI64-Level-Editor-Android-2.2.0.apk). A native app for 64-bit ARM phones on Android 8.0 and later. Open the APK to install it. It updates the older web-based editor, but starts with no edits, so send or save those first.

Then choose your Mission: Impossible (USA) ROM. Sound edits need MI64 Recomp 1.0.6 or later. SHA-256 checksums are in [`downloads/SHA256SUMS.txt`](downloads/SHA256SUMS.txt).

## Which ROM you need

The editors work only with the original USA release of Mission: Impossible, version 1.0:

| | |
|---|---|
| Game | Mission: Impossible (USA), NUS-NMIE-USA |
| Version | 1.0 (header game code NMIE, revision 0) |
| Size | 12 MB (96 Mbit) |
| SHA-1 | `7546d5df1fc93fed8205a066f1333fd7dd50c1e1` |
| MD5 | `eebdfbd7cb57202d70cfffcaaf55e93e` |

`.z64`, `.n64` and `.v64` files all work, because the editors convert the byte order themselves. The checksums above are for the `.z64` byte order. The editors refuse the European version and any modified ROM, and say which problem they found.

## No game data

The editors read everything from your own Mission: Impossible (USA) ROM when you open it. This repository contains no ROM, maps, models, textures, sounds or game text. Please don't commit a ROM: the `.gitignore` blocks `.z64`, `.n64` and `.v64` files.

## What's here

| Folder | What it is | Runs on |
|---|---|---|
| [`editor/`](editor/) | The editor: one native C++ program (SDL2, Dear ImGui, OpenGL 1.1 on Windows, OpenGL ES 1.1 on Android) | Windows 7, 8, 8.1, 10 and 11 (64-bit and 32-bit), and Android 8.0 and later (64-bit ARM) |
| [`android-editor/`](android-editor/) | The Android app around it: a small Java activity for the file picker, saving and sending edits to MI64 Recomp, plus SDL's Java classes | Android |

Windows and Android run the same code, so they make identical edits files. `editor/test/` has a tool that checks the editor's ROM reading against the earlier web editor.

## Building

- **Windows:** GCC with MinGW-w64 on Ubuntu 24.04, or in Ubuntu under WSL on Windows. In `editor/`, run `./build.sh win64` or `./build.sh win32`. See [`editor/README.txt`](editor/README.txt).
- **Android:** a JDK, the Android SDK (build-tools 35, platform 34) and NDK 27.1, plus cmake and ninja, without Gradle. In `editor/`, run `ANDROID_SDK_ROOT=... ./build.sh android` (it downloads and builds SDL 2.32.8), then `./build_apk.sh` in `android-editor/`. See [`android-editor/README.txt`](android-editor/README.txt).

## Licence

MIT, see [LICENSE](LICENSE). The third-party libraries (Dear ImGui, SDL2, miniz, dr_libs, stb_vorbis) and the fonts (Inter, Rajdhani) keep their own licences, which are included next to them.
