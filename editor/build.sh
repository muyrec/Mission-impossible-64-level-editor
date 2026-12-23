#!/bin/bash
# Builds MI64 Level Editor for Windows with MinGW-w64, or for Android with the NDK (on Ubuntu, or WSL on Windows).
#   ./build.sh win64    64-bit exe  -> build/win64/MI64 Level Editor.exe
#   ./build.sh win32    32-bit exe  -> build/win32/MI64 Level Editor.exe
#   ./build.sh android  Android libraries (arm64; MI64_ANDROID_ABI=x86_64 for x86_64) -> build/android-<abi>/ (needs the Android NDK)
#                       then ../android-editor/build_apk.sh build/android-arm64-v8a makes the APK
#   ./build.sh test     Linux test tool that dumps what the editor reads from a ROM -> build/test/coretest
# See README.txt.
set -e
cd "$(dirname "$0")"
T=${1:-win64}; O=build/$T; mkdir -p "$O"
IM=third_party/imgui
SRC="src/main.cpp src/ui.cpp src/edits.cpp src/view3d.cpp src/sounds_ui.cpp src/audio.cpp src/platform.cpp src/rom.cpp src/level.cpp src/script.cpp src/gfx.cpp src/patch.cpp src/sound.cpp src/scenery.cpp src/scenery_state.cpp"
CORE="src/rom.cpp src/level.cpp src/script.cpp src/gfx.cpp src/patch.cpp src/sound.cpp src/scenery.cpp"
IMS="$IM/imgui.cpp $IM/imgui_draw.cpp $IM/imgui_tables.cpp $IM/imgui_widgets.cpp $IM/backends/imgui_impl_sdl2.cpp $IM/backends/imgui_impl_opengl2.cpp"
CXXF="-O2 -std=c++17 -Isrc -Ithird_party -I$IM -I$IM/backends -Ithird_party/dr_libs -D_USE_MATH_DEFINES -DIMGUI_DISABLE_OBSOLETE_FUNCTIONS -DIMGUI_USER_CONFIG=\"imconfig_mi64.h\" -Wno-unused-result"

# SDL 2.30.9 for MinGW (zlib licence), downloaded once from the SDL project's GitHub releases.
SDL_VER=2.30.9
SDL_URL=https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VER/SDL2-devel-$SDL_VER-mingw.tar.gz
SDL_SHA=b188d165dc4a0372042bff3d0c18e9bb90772581e92a7b8b47b521b47714f75c
get_sdl() {
    [ -d third_party/SDL2-$SDL_VER ] && return
    echo "Downloading SDL $SDL_VER..."
    curl -fL -o third_party/sdl2-mingw.tar.gz "$SDL_URL"
    echo "$SDL_SHA  third_party/sdl2-mingw.tar.gz" | sha256sum -c -
    tar xzf third_party/sdl2-mingw.tar.gz -C third_party
}

case $T in
  win64|win32)
    get_sdl
    [ $T = win64 ] && P=x86_64-w64-mingw32 || P=i686-w64-mingw32
    SD=third_party/SDL2-$SDL_VER/$P
    CXX="$P-g++"; CC="$P-gcc"
    # imgui and the C libraries rarely change: build them once
    for f in $IMS; do o=$O/$(basename $f .cpp).o; [ -f $o ] || $CXX $CXXF -I$SD/include/SDL2 -c $f -o $o; done
    [ -f $O/miniz.o ] || $CC -O2 -c third_party/miniz.c -o $O/miniz.o
    [ -f $O/decoders.o ] || $CC -O2 -Ithird_party/dr_libs -c src/decoders.c -o $O/decoders.o
    [ -f $O/res.o ] || $P-windres res/app.rc -O coff -o $O/res.o
    OBJS=""; for f in $SRC; do o=$O/$(basename $f .cpp).o; $CXX $CXXF -I$SD/include/SDL2 -c $f -o $o & OBJS="$OBJS $o"; done; wait
    $CXX -o "$O/MI64 Level Editor.exe" $OBJS $O/imgui*.o $O/miniz.o $O/decoders.o $O/res.o -L$SD/lib -static -static-libgcc -static-libstdc++ -mwindows \
      -lmingw32 -lSDL2main -lSDL2 -lopengl32 -lsetupapi -lwinmm -limm32 -lversion -lole32 -loleaut32 -lgdi32 -luser32 -lshell32 -lcomdlg32 -luuid -ladvapi32
    $P-strip "$O/MI64 Level Editor.exe"
    ls -la "$O/MI64 Level Editor.exe";;
  android)
    # libmain.so and libSDL2.so for the Android app, with the Android NDK (r27). ABI: MI64_ANDROID_ABI=arm64 (default) or x86_64.
    # SDL 2.32.8 is downloaded and built here; its Java side is in ../android-editor/java/org/libsdl (same version).
    SDKR=${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Android/Sdk}}; NDK=${ANDROID_NDK:-$SDKR/ndk/27.1.12297006}; TC=$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin
    [ -x "$TC/clang" ] || { echo "Android NDK not found: set ANDROID_NDK or ANDROID_SDK_ROOT"; exit 1; }
    ABI=arm64-v8a; TR=aarch64-linux-android; [ "${MI64_ANDROID_ABI:-arm64}" = x86_64 ] && { ABI=x86_64; TR=x86_64-linux-android; }
    O=build/android-$ABI; mkdir -p $O
    SDLV=2.32.8; SDLS=third_party/SDL2-$SDLV; SDLB=build/sdl2-android-$ABI
    if [ ! -f $SDLS/include/SDL.h ]; then
      mkdir -p third_party; curl -sSfL -o third_party/SDL2-$SDLV.tar.gz https://github.com/libsdl-org/SDL/releases/download/release-$SDLV/SDL2-$SDLV.tar.gz
      echo "0ca83e9c9b31e18288c7ec811108e58bac1f1bb5ec6577ad386830eac51c787e  third_party/SDL2-$SDLV.tar.gz" | sha256sum -c - >/dev/null
      tar xzf third_party/SDL2-$SDLV.tar.gz -C third_party
    fi
    if [ ! -f $SDLB/libSDL2.so ]; then
      cmake -S $SDLS -B $SDLB -G Ninja -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake -DANDROID_ABI=$ABI -DANDROID_PLATFORM=26 \
        -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF >/dev/null && ninja -C $SDLB >/dev/null
    fi
    SI="-I$SDLS/include -I$SDLB/include-config-release/SDL2"
    CXX="$TC/${TR}26-clang++"; CC="$TC/${TR}26-clang"
    AF="-fPIC -ffunction-sections -fdata-sections"
    for f in $IM/imgui.cpp $IM/imgui_draw.cpp $IM/imgui_tables.cpp $IM/imgui_widgets.cpp $IM/backends/imgui_impl_sdl2.cpp; do o=$O/$(basename $f .cpp).o; [ -f $o ] || $CXX $CXXF $AF $SI -c $f -o $o; done
    [ -f $O/miniz.o ] || $CC -O2 $AF -c third_party/miniz.c -o $O/miniz.o
    [ -f $O/decoders.o ] || $CC -O2 $AF -Ithird_party/dr_libs -c src/decoders.c -o $O/decoders.o
    OBJS=""; for f in $SRC src/render_gles1.cpp; do o=$O/$(basename $f .cpp).o; $CXX $CXXF $AF $SI -c $f -o $o & OBJS="$OBJS $o"; done; wait
    $CXX -shared -o $O/libmain.so $OBJS $O/imgui*.o $O/miniz.o $O/decoders.o -L$SDLB -lSDL2 -lGLESv1_CM -llog -landroid -static-libstdc++ -Wl,--gc-sections -Wl,-z,max-page-size=16384
    $TC/llvm-strip --strip-unneeded $O/libmain.so; cp $SDLB/libSDL2.so $O/; $TC/llvm-strip --strip-unneeded $O/libSDL2.so
    ls -la $O/libmain.so $O/libSDL2.so;;
  test)
    [ -f $O/miniz.o ] || gcc -O2 -c third_party/miniz.c -o $O/miniz.o
    g++ $CXXF -o $O/coretest test/coretest.cpp $CORE $O/miniz.o
    ls -la $O/coretest;;
  *) echo "usage: ./build.sh win64 | win32 | test"; exit 1;;
esac
