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

- **Windows 2.1.0:** [MI64-Level-Editor-Windows-2.1.0.zip](downloads/MI64-Level-Editor-Windows-2.1.0.zip). Works on Windows 7 to 11 and includes 64-bit and 32-bit exes. Extract it and run `MI64 Level Editor.exe`. If Windows says it protected your PC, choose **More info**, then **Run anyway**, because the program isn't signed.
- **Android 1.4.0:** [MI64-Level-Editor-Android-1.4.0.apk](downloads/MI64-Level-Editor-Android-1.4.0.apk). Works on Android 8.0 and later. Open the APK to install it.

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
| [`windows-editor/`](windows-editor/) | Native C++ program (SDL2, Dear ImGui, OpenGL 1.1) | Windows 7, 8, 8.1, 10 and 11, 64-bit and 32-bit |
| [`android-editor/`](android-editor/) | The editor as a web page (`www/`) inside a small Android app | Android 8.0 and later. The `www/` folder also runs in Chrome or Edge on any computer |

Both editors read the ROM with the same logic, so they make identical edits files. `windows-editor/test/` has a tool that checks this.

## Building

- **Windows:** GCC with MinGW-w64 on Ubuntu 24.04, or in Ubuntu under WSL on Windows. Run `./build.sh win64` or `./build.sh win32`. See [`windows-editor/README.txt`](windows-editor/README.txt).
- **Android:** a JDK and the Android SDK (build-tools 35, platform 34), without Gradle. Run `ANDROID_SDK_ROOT=... ./build_apk.sh`. See [`android-editor/README.txt`](android-editor/README.txt).

## Licence

MIT, see [LICENSE](LICENSE). The third-party libraries (Dear ImGui, SDL2, miniz, dr_libs, stb_vorbis, three.js, fflate) and the fonts (Inter, Rajdhani) keep their own licences, which are included next to them.
