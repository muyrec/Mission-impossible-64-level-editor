#!/bin/bash
# Builds MI64 Level Editor without Gradle. Output: out/MI64LevelEditor.apk
# Usage: ANDROID_SDK_ROOT=/path/to/android-sdk ./build_apk.sh   (see README.txt)
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"; A="$HERE/android"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
[ -n "$SDK" ] || { echo "Set ANDROID_SDK_ROOT to your Android SDK folder (see README.txt)."; exit 1; }; BT="$SDK/build-tools/35.0.0"; JAR="$SDK/platforms/android-34/android.jar"
OUT="$HERE/out"; W="$OUT/work"; rm -rf "$W"; mkdir -p "$W"/{gen,classes,dex,stage/assets}
"$BT/aapt2" compile --dir "$A/res" -o "$W/res.zip"
"$BT/aapt2" link -I "$JAR" --manifest "$A/AndroidManifest.xml" -o "$W/base.apk" --java "$W/gen" "$W/res.zip" --auto-add-overlay
# quoted, so folders with spaces in their names work
find "$A/src" "$W/gen" -name '*.java' | sed 's/.*/"&"/' > "$W/sources.txt"
javac -nowarn --release 11 -cp "$JAR" -d "$W/classes" @"$W/sources.txt" 2> "$W/javac.log" || { cat "$W/javac.log"; exit 1; }
mapfile -t CLASSES < <(find "$W/classes" -name '*.class')
"$BT/d8" --release --min-api 26 --lib "$JAR" --output "$W/dex" "${CLASSES[@]}"
# The page and its libraries only. No game data: everything is read from the player's ROM.
cp -r "$HERE/www" "$W/stage/assets/www"; rm -f "$W/stage/assets/www/rom.z64"
cp "$W/dex/classes.dex" "$W/stage/"
cp "$W/base.apk" "$W/unaligned.apk"
(cd "$W/stage" && zip -qr "$W/unaligned.apk" assets classes.dex)
"$BT/zipalign" -f -P 16 4 "$W/unaligned.apk" "$W/aligned.apk"
# Your signing key: made on the first build. Keep it, or later builds won't install as updates.
KS="${MI64_KEYSTORE:-$HERE/release.keystore}"
[ -f "$KS" ] || keytool -genkeypair -keystore "$KS" -storepass mi64edit -keypass mi64edit -alias mi64editor \
    -dname "CN=MI64 Level Editor" -keyalg RSA -keysize 2048 -validity 10000 >/dev/null 2>&1
"$BT/apksigner" sign --ks "$KS" --ks-pass pass:mi64edit --key-pass pass:mi64edit --out "$OUT/MI64LevelEditor.apk" "$W/aligned.apk"
"$BT/apksigner" verify "$OUT/MI64LevelEditor.apk" && ls -l "$OUT/MI64LevelEditor.apk"
