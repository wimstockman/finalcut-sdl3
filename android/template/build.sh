#!/bin/sh
# Builds the APK of this app, without Gradle:  sh android/build.sh
#
#   ANDROID_HOME   Android SDK, or the stand-in tools (default: ~/Android/Sdk)
#   ANDROID_NDK    NDK (default: the newest one in $ANDROID_HOME/ndk)
#   FINALCUT       your copy of finalcut-sdl3 (default: see finalcut.path)
#   ABIS           "arm64-v8a" by default; also armeabi-v7a x86_64 x86
#   KEYSTORE, KEY_ALIAS, KEYSTORE_PASS
#                  your signing key; by default a key is made once in
#                  ~/.config/finalcut-android and used for all your apps
set -eu
cd "$(dirname "$0")"
here=$(pwd)
out=$here/build
ABIS=${ABIS:-arm64-v8a}
MIN_SDK=26
SDL_COMMIT=402fc52af4e731184ad6a704068b5ccd27d8f1b8
TTF_COMMIT=6850f071849216643cb5f65194bd017fb71e8535

die() { echo "Error: $*" >&2; exit 1; }
newest() { ls -d "$1"/* 2>/dev/null | sort -V | tail -1; }

for t in cmake ninja java javac keytool zip git; do
  command -v $t >/dev/null || die "$t is not installed"
done
for d in "${ANDROID_HOME:-}" "${ANDROID_SDK_ROOT:-}" "$HOME/Android/Sdk" "$HOME/Library/Android/sdk"; do
  [ -n "$d" ] && [ -d "$d" ] && sdk=$(cd "$d" && pwd) && break
done
[ -n "${sdk:-}" ] || die "no Android SDK: set ANDROID_HOME"
ndk=${ANDROID_NDK:-${ANDROID_NDK_HOME:-$(newest "$sdk/ndk")}}
[ -f "$ndk/build/cmake/android.toolchain.cmake" ] || die "no NDK in $sdk/ndk: set ANDROID_NDK"
tools=${BUILD_TOOLS:-$(newest "$sdk/build-tools")}
[ -x "$tools/aapt" ] || die "no build-tools in $sdk"
platform=$(newest "$sdk/platforms")
[ -f "$platform/android.jar" ] || die "no platform in $sdk"

# 1. The libraries: shared by all your apps
deps=${XDG_CACHE_HOME:-$HOME/.cache}/finalcut-android
mkdir -p "$deps"

fetch()  # name, url, commit
{
  [ "$(cat "$deps/$1/.ready" 2>/dev/null)" = "$3" ] && return 0
  echo "Downloading $1 ..."
  [ -d "$deps/$1/.git" ] || git init -q "$deps/$1"
  git -C "$deps/$1" fetch -q --depth 1 "$2" "$3"
  git -C "$deps/$1" checkout -q -f FETCH_HEAD
  [ "$1" != SDL_ttf ] || git -C "$deps/$1" submodule --quiet update --init --depth 1 external/freetype
  echo "$3" > "$deps/$1/.ready"
}

fetch SDL https://github.com/libsdl-org/SDL $SDL_COMMIT
fetch SDL_ttf https://github.com/libsdl-org/SDL_ttf $TTF_COMMIT

if [ -z "${FINALCUT:-}" ] && [ -f finalcut.path ]; then
  FINALCUT=$(cat finalcut.path)
  [ -d "$FINALCUT" ] || FINALCUT=
fi
if [ -z "${FINALCUT:-}" ]; then
  FINALCUT=$deps/finalcut
  [ -d "$FINALCUT" ] || git clone -q --depth 1 -b android-support \
    https://github.com/wimstockman/finalcut-sdl3 "$FINALCUT"
fi
[ -f "$FINALCUT/android/include/term.h" ] \
  || die "$FINALCUT has no Android support: use the branch android-support"
FINALCUT=$(cd "$FINALCUT" && pwd)

app=$(sed -n 's/.*[[:space:]]package="\([^"]*\)".*/\1/p' AndroidManifest.xml | head -1)
app=${app##*.}
[ -n "$app" ] || die "no package name in AndroidManifest.xml"
echo "App $app, FINAL CUT $FINALCUT"
echo "SDK $sdk, NDK $(basename "$ndk"), $(basename "$tools"), $(basename "$platform")"

rm -rf "$out/apk" "$out/assets" "$out/classes" "$out/dex"
mkdir -p "$out/apk" "$out/classes" "$out/dex"

# 2. The C++ code
set --
if command -v ccache >/dev/null; then
  set -- -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache
fi
for abi in $ABIS; do
  echo "== C++ for $abi (the first time this takes a few minutes)"
  cmake -S "$here" -B "$out/$abi" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="$abi" -DANDROID_PLATFORM=android-$MIN_SDK \
    -DANDROID_STL=c++_static -DDEPS="$deps" -DFINALCUT="$FINALCUT" "$@" \
    > "$out/cmake-$abi.log" 2>&1 \
    || { tail -20 "$out/cmake-$abi.log"; die "cmake failed"; }
  cmake --build "$out/$abi" --target main
  mkdir -p "$out/apk/lib/$abi"
  strip=$(ls "$ndk"/toolchains/llvm/prebuilt/*/bin/llvm-strip | head -1)
  "$strip" --strip-unneeded -o "$out/apk/lib/$abi/libmain.so" "$out/$abi/libmain.so"
done

# 3. The Java shell
echo "== Java"
javac -nowarn -Xlint:none --release 8 -cp "$platform/android.jar" -d "$out/classes" \
  "$deps"/SDL/android-project/app/src/main/java/org/libsdl/app/*.java \
  $(find java -name '*.java') 2> "$out/javac.log" \
  || { cat "$out/javac.log"; die "javac failed"; }
rm -f "$out/classes.jar"
(cd "$out/classes" && zip -qr ../classes.jar .)
"$tools/d8" --release --min-api $MIN_SDK --lib "$platform/android.jar" \
  --output "$out/dex" "$out/classes.jar"
cp "$out/dex/classes.dex" "$out/apk/"

# 4. Package, align and sign
echo "== APK"
cp -R assets "$out/assets"
if [ -d data ]; then
  cp -R data "$out/assets/data"
  (cd data && find . -type f | sed 's,^\./,,' | sort) > "$out/assets/data.txt"
fi
rm -f "$out/unsigned.apk" "$out/aligned.apk"
"$tools/aapt" package -f -M AndroidManifest.xml -S res -A "$out/assets" --ignore-assets '!.git:!.svn' \
  -I "$platform/android.jar" -0 arsc -F "$out/unsigned.apk"
(cd "$out/apk" && zip -qr ../unsigned.apk classes.dex lib)
"$tools/zipalign" -f -p 4 "$out/unsigned.apk" "$out/aligned.apk"

if [ -z "${KEYSTORE:-}" ]; then
  KEYSTORE=${XDG_CONFIG_HOME:-$HOME/.config}/finalcut-android/key.keystore
  KEY_ALIAS=app
  KEYSTORE_PASS=finalcut
  if [ ! -f "$KEYSTORE" ]; then
    (umask 077; mkdir -p "$(dirname "$KEYSTORE")"
    keytool -genkeypair -keystore "$KEYSTORE" -storepass "$KEYSTORE_PASS" \
      -alias "$KEY_ALIAS" -keyalg RSA -keysize 2048 -validity 10000 \
      -dname "CN=FINAL CUT apps" 2>/dev/null) || die "keytool failed"
    echo "Made your signing key: $KEYSTORE"
    echo "Keep a copy: without it you cannot update your apps on a phone"
  fi
fi

set -- --ks "$KEYSTORE" --min-sdk-version $MIN_SDK --out "$out/$app.apk"
[ -n "${KEY_ALIAS:-}" ] && set -- "$@" --ks-key-alias "$KEY_ALIAS"
if [ -n "${KEYSTORE_PASS:-}" ]; then
  export KEYSTORE_PASS
  set -- "$@" --ks-pass env:KEYSTORE_PASS
fi
"$tools/apksigner" sign "$@" "$out/aligned.apk"
"$tools/apksigner" verify "$out/$app.apk"
echo "Ready: $out/$app.apk"
echo "Install: adb install -r \"$out/$app.apk\""
