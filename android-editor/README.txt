MI64 Level Editor 1.3.1 for Android: source code
=================================================

The editor reads everything it shows from the player's own Mission: Impossible
(USA) N64 ROM. No game data is in this source.

What's here
  www/                The editor itself, a web page that the app shows in a WebView.
    index.html        Screens and editing: 2D map, 3D view, scripts, text, sounds.
    mi64data.js       Reads the ROM: levels, placements, maps, models, textures,
                      scripts, dialogue, sound banks (VADPCM decode and encode),
                      and writes the edits file (MI64PATCH 3) for MI64 Recomp.
    lib/              three.js (3D) and fflate (zip), both MIT. Licences inside.
    fonts/            Inter and Rajdhani (SIL Open Font License). Licences inside.
  android/            The Android wrapper.
    src/.../EditorActivity.java  WebView, file picking, saving, sending edits to the game.
    src/.../EditsProvider.java   Hands the edits file to MI64 Recomp.
    AndroidManifest.xml          Package com.mi64.leveleditor, version 1.3.1 (code 7),
                                 Android 8.0 (API 26) and later.
  build_apk.sh        Builds the APK without Gradle.

Building the APK
  Needs bash (Linux, macOS, or WSL on Windows), a JDK (17 or later; built with
  21), zip, and the Android SDK with build-tools 35.0.0 and platform android-34:

    sdkmanager "build-tools;35.0.0" "platforms;android-34"
    ANDROID_SDK_ROOT=/path/to/android-sdk ./build_apk.sh

  The APK is written to out/MI64LevelEditor.apk.

Signing
  The first build makes a signing key, release.keystore (password mi64edit),
  next to the script. Keep it: later builds must be signed with the same key
  to install as updates. To use a key you already have, set MI64_KEYSTORE.
  Your builds have a different key from the APK on the download page, so
  Android won't install one over the other. Save your edits file first, then
  uninstall the old app and install yours.

Trying the editor without a phone
  The www folder also runs in Chrome or Edge on a computer:
    cd www && python3 -m http.server 8000
  then open http://localhost:8000/ and choose the ROM.

Licence
  The editor's own code is under the MIT License (see LICENSE in the
  repository's main folder). three.js, fflate and the fonts keep their own licences,
  which are next to them in www/lib and www/fonts.
