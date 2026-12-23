MI64 Level Editor for Android: the app
======================================

The Android app is the same C++ editor as the Windows program, drawn with
OpenGL ES 1.1 and controlled by touch. This folder holds the Java side:

  java/com/mi64/leveleditor/EditorActivity.java
                   Starts the editor (an SDL activity) and does what only
                   Android can: the file picker, saving to a place the person
                   chooses, and handing edits to MI64 Recomp.
  java/com/mi64/leveleditor/EditsProvider.java
                   Lets MI64 Recomp read the edits file it was sent.
  java/org/libsdl/app/
                   SDL 2.32.8's own Java classes (unchanged).
  AndroidManifest.xml, res/
                   App name, icons, landscape screen, version 2.2.0 (code 9).
  build_apk.sh     Builds and signs the APK without Gradle.

Building (Ubuntu 24.04, or Ubuntu under WSL)
--------------------------------------------
  You need a JDK (17 or later), the Android SDK with platform 34, build-tools
  35.0.0 and NDK 27.1.12297006, plus cmake, ninja and curl.

    export ANDROID_SDK_ROOT=/path/to/Android/Sdk
    cd editor && ./build.sh android         # downloads and builds SDL 2.32.8 too
    cd ../android-editor && ./build_apk.sh  # -> out/MI64LevelEditor.apk

  The APK is signed with release.keystore in this folder, or the key named by
  MI64_KEYSTORE. If there is none, a new one is made; an APK signed with a
  different key can't install over one already on a phone, so keep the key.
  For x86_64 too (emulators, Chromebooks): MI64_ANDROID_ABI=x86_64 ./build.sh
  android, then ./build_apk.sh ../editor/build/android-arm64-v8a
  ../editor/build/android-x86_64.
