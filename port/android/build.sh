#!/bin/sh
# Builds the Android app of Peter: $BUILD/peter.apk (a signed APK for 64-bit ARM and 32-bit ARM, Android 5.0+).
#
#   sh android/build.sh
#
# Needs: the Android SDK (build-tools with aapt2, d8, zipalign, apksigner; platforms/android-28 or newer), the NDK r21 (CMake toolchain),
# CMake, Ninja, a JDK (javac, keytool), zip.  Environment (all optional when the tools are in the usual places):
#   ANDROID_HOME   the SDK                         ANDROID_NDK   the NDK folder (default $ANDROID_HOME/ndk/*)
#   ABIS           default "arm64-v8a armeabi-v7a"  BUILD         the folder of the build (default /tmp/peter-android)
#   PETER_KEYSTORE, PETER_KEYSTORE_PASS, PETER_KEY_ALIAS   the key that signs the APK; it is never part of the repository.
#                  Without it a key for tests is made in $BUILD (the APK then cannot be updated by a build with another key).
set -e
cd "$(dirname "$0")"
HERE=$(pwd)
PORT=$(dirname "$HERE")
BUILD=${BUILD:-/tmp/peter-android}
ABIS=${ABIS:-"arm64-v8a armeabi-v7a"}
: "${ANDROID_HOME:?set ANDROID_HOME to the Android SDK}"
[ -n "$ANDROID_NDK" ] || ANDROID_NDK=$(ls -d "$ANDROID_HOME"/ndk/* | sort -V | tail -1)
ANDROID_JAR=${ANDROID_JAR:-$(ls -d "$ANDROID_HOME"/platforms/android-*/android.jar | sort -V | tail -1)}
BT=$(ls -d "$ANDROID_HOME"/build-tools/* | sort -V | tail -1)

rm -rf "$BUILD/apk" "$BUILD/gen" "$BUILD/classes" "$BUILD/res.zip"
mkdir -p "$BUILD/apk" "$BUILD/gen" "$BUILD/classes"

# --- 1. the runtime (libpeter.so) for every ABI ---
for A in $ABIS; do
  cmake -S "$PORT" -B "$BUILD/native-$A" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=$A -DANDROID_PLATFORM=android-21 -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release \
    "-DCMAKE_CXX_FLAGS_RELEASE=-O3 -DNDEBUG" -DPET_BACKEND=android > "$BUILD/native-$A.log" 2>&1
  ninja -C "$BUILD/native-$A" >> "$BUILD/native-$A.log" 2>&1 || { tail -30 "$BUILD/native-$A.log"; exit 1; }
  mkdir -p "$BUILD/apk/lib/$A"
  cp "$BUILD/native-$A/libpeter.so" "$BUILD/apk/lib/$A/libpeter.so"
  STRIP=$(ls "$ANDROID_NDK"/toolchains/llvm/prebuilt/*/bin/llvm-strip)
  "$STRIP" --strip-unneeded "$BUILD/apk/lib/$A/libpeter.so"
done

# --- 2. resources (aapt2) and R.java ---
"$BT/aapt2" compile --dir res -o "$BUILD/res.zip"
"$BT/aapt2" link -o "$BUILD/base.apk" -I "$ANDROID_JAR" --manifest AndroidManifest.xml --java "$BUILD/gen" \
  --emit-ids "$BUILD/res-ids.txt" --min-sdk-version 21 --target-sdk-version 28 --auto-add-overlay "$BUILD/res.zip"

# --- 3. Java -> classes.dex ---
javac -nowarn -source 8 -target 8 -bootclasspath "$ANDROID_JAR" -d "$BUILD/classes" src/io/github/comhon/peter/*.java $(find "$BUILD/gen" -name '*.java') 2>&1 | grep -v "^Note:\|warning: \[options\]" || true
[ -f "$BUILD/classes/io/github/comhon/peter/MainActivity.class" ] || { echo "javac failed" >&2; exit 1; }
(cd "$BUILD/classes" && jar cf ../classes.jar .)
"$BT/d8" --lib "$ANDROID_JAR" --min-api 21 --output "$BUILD/apk" "$BUILD/classes.jar"

# --- 3b. the template of the applications that the editor makes (the program, the package and the label are added by the editor; no signature) ---
#     "$BUILD/peter-game.apk" (it is also a part of the editor of the app: assets/runtimes/android); it has the same code and the runtime, a manifest of its own and plain launcher icons only (the editor replaces them)
rm -rf "$BUILD/game" "$BUILD/gameres"; mkdir -p "$BUILD/game"
cp -r res "$BUILD/gameres"
rm -rf "$BUILD/gameres/mipmap-anydpi-v26" "$BUILD/gameres/drawable-nodpi"		# an adaptive icon would hide the icon that the editor makes
# the label of the application: "Peter game" (the editor puts the title there) and a placeholder for every language of game-locales.txt (the editor puts the title in that language there)
printf '<?xml version="1.0" encoding="utf-8"?>\n<resources>\n    <string name="game_label">Peter game</string>\n</resources>\n' > "$BUILD/gameres/values/game_label.xml"
grep -v '^#' "$HERE/game-locales.txt" | while read L; do
  [ -n "$L" ] || continue
  mkdir -p "$BUILD/gameres/values-$L"
  printf '<?xml version="1.0" encoding="utf-8"?>\n<resources>\n    <string name="game_label">@@LABEL:%s@@</string>\n</resources>\n' "$L" > "$BUILD/gameres/values-$L/game_label.xml"
done
"$BT/aapt2" compile --dir "$BUILD/gameres" -o "$BUILD/game/res.zip"
# the code (classes.dex) was compiled against the ids of the main application (R.java); this link leaves out some resources and adds others (game_label), so without the
# ids of the main link every resource after such a change would get another id and the exported application would show the neighbours of the texts and icons
# (the names in the file carry the package, which is another one in the template)
sed 's/^io\.github\.comhon\.peter:/io.github.comhon.peter.game:/' "$BUILD/res-ids.txt" > "$BUILD/game/res-ids.txt"
"$BT/aapt2" link -o "$BUILD/game/base.apk" -I "$ANDROID_JAR" --manifest AndroidManifest-game.xml \
  --stable-ids "$BUILD/game/res-ids.txt" --min-sdk-version 21 --target-sdk-version 28 --auto-add-overlay "$BUILD/game/res.zip"
cp "$BUILD/game/base.apk" "$BUILD/game/unsigned.apk"
(cd "$BUILD/apk" && zip -q -r "$BUILD/game/unsigned.apk" classes.dex lib)
"$BT/zipalign" -f -p 4 "$BUILD/game/unsigned.apk" "$BUILD/peter-game.apk"
ls -la "$BUILD/peter-game.apk"

# --- 3c. the editor (a program of its own, libpetedit.so, see build_editor.sh) and the runtimes that it makes programs from ---
sh "$HERE/build_editor.sh"
mkdir -p "$BUILD/apk-editor"
rm -rf "$BUILD/apk-editor/lib" "$BUILD/apk-editor/assets"
for A in $ABIS; do mkdir -p "$BUILD/apk-editor/lib/$A"; cp "$BUILD/editor-$A/libpetedit.so" "$BUILD/apk-editor/lib/$A/libpetedit.so"; done
mkdir -p "$BUILD/apk-editor/assets/fonts"
cp "$PORT/fonts/Roboto-Regular.ttf" "$PORT/fonts/Roboto-Medium.ttf" "$BUILD/apk-editor/assets/fonts/"
mkdir -p "$BUILD/apk-editor/assets/runtimes/android"
cp "$BUILD/peter-game.apk" "$BUILD/apk-editor/assets/runtimes/android/peter-game.apk"
# the runtimes for Windows (tools/build_runtime_windows.sh) and Linux (a build of the sdl2 player): any that the folder has
#   PETER_RUNTIMES_SRC/windows-x86/peter.exe, SDL2.dll     PETER_RUNTIMES_SRC/linux-x86_64/peter
if [ -n "$PETER_RUNTIMES_SRC" ] && [ -d "$PETER_RUNTIMES_SRC" ]; then
  for d in windows-x86 linux-x86_64; do [ -d "$PETER_RUNTIMES_SRC/$d" ] && cp -r "$PETER_RUNTIMES_SRC/$d" "$BUILD/apk-editor/assets/runtimes/$d"; done
fi
# the text of the lessons (written for the editor of the app)
mkdir -p "$BUILD/apk-editor/assets/lessons"
python3 -I "$HERE/../tools/genlessons.py" "$BUILD/apk-editor/assets/lessons/lessons.json" "$HERE/lessons"

# --- 4. the APK: resources + classes.dex + libraries + assets ---
cp "$BUILD/base.apk" "$BUILD/unsigned.apk"
(cd "$BUILD/apk" && zip -q -r "$BUILD/unsigned.apk" classes.dex lib)
(cd "$BUILD/apk-editor" && zip -q -r -0 "$BUILD/unsigned.apk" lib assets)
"$BT/zipalign" -f -p 4 "$BUILD/unsigned.apk" "$BUILD/aligned.apk"

# --- 5. signing ---
if [ -n "$PETER_KEYSTORE" ]; then
  [ -f "$PETER_KEYSTORE" ] || { echo "PETER_KEYSTORE not found" >&2; exit 1; }
  KS=$PETER_KEYSTORE; KSALIAS=${PETER_KEY_ALIAS:-peter}; KS_PASS=$PETER_KEYSTORE_PASS
  echo "signing with the key $KS"
else
  KS=$BUILD/test.keystore; KSALIAS=peter; KS_PASS=android
  [ -f "$KS" ] || keytool -genkeypair -keystore "$KS" -alias peter -keyalg RSA -keysize 2048 -validity 10000 -storepass android -keypass android -dname "CN=Peter test key" > /dev/null 2>&1
  echo "signing with a key for tests (set PETER_KEYSTORE for a release key)"
fi
export KS_PASS
"$BT/apksigner" sign --ks "$KS" --ks-key-alias "$KSALIAS" --ks-pass env:KS_PASS --key-pass env:KS_PASS --out "$BUILD/peter.apk" "$BUILD/aligned.apk"
"$BT/apksigner" verify "$BUILD/peter.apk"
ls -la "$BUILD/peter.apk"
echo "built $BUILD/peter.apk"

