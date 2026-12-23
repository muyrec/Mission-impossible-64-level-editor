#!/bin/bash
# Builds the native MI64 Level Editor APK (C++ editor + SDL2) without Gradle, using only Android SDK tools.
# Usage: ./build_apk.sh [folder with libmain.so and libSDL2.so]   (first: cd ../editor && ./build.sh android)
# The SDK comes from ANDROID_SDK_ROOT (or ANDROID_HOME); the signing key from MI64_KEYSTORE (default: release.keystore here).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:?set ANDROID_SDK_ROOT to your Android SDK}}"; BT="$SDK/build-tools/35.0.0"; JAR="$SDK/platforms/android-34/android.jar"
NDK="$SDK/ndk/27.1.12297006"; LIBS="${1:-$HERE/../editor/build/android-arm64-v8a}"
OUT="$HERE/out"; W="$OUT/work"; rm -rf "$W"; mkdir -p "$W"/{classes,dex,stage/lib/arm64-v8a}
"$BT/aapt2" compile --dir "$HERE/res" -o "$W/res.zip"
"$BT/aapt2" link -I "$JAR" --manifest "$HERE/AndroidManifest.xml" -o "$W/base.apk" "$W/res.zip" --auto-add-overlay
mapfile -t SRCS < <(find "$HERE/java" -name '*.java')
javac -nowarn --release 11 -cp "$JAR" -d "$W/classes" "${SRCS[@]}" 2>&1 | grep -v "^warning\|^Note:\|warnings\?$" || true
mapfile -t CLASSES < <(find "$W/classes" -name '*.class')
"$BT/d8" --release --min-api 26 --lib "$JAR" --output "$W/dex" "${CLASSES[@]}"
cp "$LIBS/libmain.so" "$LIBS/libSDL2.so" "$W/stage/lib/arm64-v8a/"
cp "$NDK/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so" "$W/stage/lib/arm64-v8a/"
# optional second folder: x86_64 libraries (emulators, Chromebooks)
if [ -n "${2:-}" ]; then mkdir -p "$W/stage/lib/x86_64"; cp "$2/libmain.so" "$2/libSDL2.so" "$W/stage/lib/x86_64/"
    cp "$NDK/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/x86_64-linux-android/libc++_shared.so" "$W/stage/lib/x86_64/"; fi
cp "$W/dex/classes.dex" "$W/stage/"
cp "$W/base.apk" "$W/unaligned.apk"
(cd "$W/stage" && zip -qr -0 "$W/unaligned.apk" lib && zip -qr "$W/unaligned.apk" classes.dex)
"$BT/zipalign" -f -P 16 4 "$W/unaligned.apk" "$W/aligned.apk"
KS="${MI64_KEYSTORE:-$HERE/release.keystore}"
[ -f "$KS" ] || keytool -genkeypair -keystore "$KS" -storepass mi64edit -keypass mi64edit -alias mi64editor \
    -dname "CN=MI64 Level Editor" -keyalg RSA -keysize 2048 -validity 10000 >/dev/null 2>&1
"$BT/apksigner" sign --ks "$KS" --ks-pass pass:mi64edit --key-pass pass:mi64edit --out "$OUT/MI64LevelEditor.apk" "$W/aligned.apk"
"$BT/apksigner" verify "$OUT/MI64LevelEditor.apk" && ls -l "$OUT/MI64LevelEditor.apk"
