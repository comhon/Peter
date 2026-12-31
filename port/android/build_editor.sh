#!/bin/sh
# Builds the editor of Peter as a program for Android: $BUILD/editor-ABI/libpetedit.so (an executable file with the name of a library:
# the application starts it from its folder of the libraries; the system lets applications start programs from there only).
#
# The editor keeps addresses in 32 bits (it is the Win32 editor of Peter, run on a shim of the Windows API), so it has to live in the low
# 4 GB of the address space: a static executable at a fixed address (a library of Android is loaded high, and Android does not allow
# executables that are not static and not position independent).  Its screen and input go through the pipes of the process (WinUiRemote.cpp).
#
#   sh android/build_editor.sh          (the environment of build.sh: ANDROID_HOME, ANDROID_NDK, ABIS, BUILD)
set -e
cd "$(dirname "$0")"
PORT=$(dirname "$(pwd)")
BUILD=${BUILD:-/tmp/peter-android}
ABIS=${ABIS:-"arm64-v8a armeabi-v7a"}
: "${ANDROID_HOME:?set ANDROID_HOME to the Android SDK}"
[ -n "$ANDROID_NDK" ] || ANDROID_NDK=$(ls -d "$ANDROID_HOME"/ndk/* | sort -V | tail -1)
TC=$(ls -d "$ANDROID_NDK"/toolchains/llvm/prebuilt/*)
ED=$PORT/src/ed
SH=$PORT/src/winshim
EX=$PORT/src/export
for A in $ABIS; do
  case $A in
    arm64-v8a) T=aarch64-linux-android21 ;;
    armeabi-v7a) T=armv7a-linux-androideabi21 ;;
    x86_64) T=x86_64-linux-android21 ;;
    x86) T=i686-linux-android21 ;;
    *) echo "ABI $A?" >&2; exit 1 ;;
  esac
  O=$BUILD/editor-$A
  rm -rf "$O"; mkdir -p "$O/petedit.dir/src/ed" "$O/petedit.dir/src/winshim" "$O/petedit.dir/src/rt" "$O/export"
  CXX="$TC/bin/clang++ --target=$T"
  # the sources of the editor are written for the compiler of the year 1998: clang takes them in its mode for old Visual C++
  # the sources of the editor include files as "JPEG\\jerror.c" (Windows): the compiler of the NDK takes the backslash as a part of the name, so
  # files with such names (links) are made in a folder for the includes
  mkdir -p "$O/inc"
  python3 -I - "$ED" "$O/inc" <<'PY'
import os, re, sys
ed, out = sys.argv[1:3]
names = {}
for root, d, files in os.walk(ed):
    for f in files:
        names[os.path.relpath(os.path.join(root, f), ed).replace(os.sep, '/').lower()] = os.path.join(root, f)
for root, d, files in os.walk(ed):
    for f in files:
        if not f.lower().endswith(('.c', '.cpp', '.h', '.inc')): continue
        for line in open(os.path.join(root, f), 'rb').read().decode('latin-1').splitlines():
            m = re.match(r'\s*#\s*include\s*"([^"]*\\[^"]*)"', line)
            if m:
                t = names.get(re.sub(r'\\+', '/', m.group(1)).lower())
                if t and not os.path.lexists(os.path.join(out, m.group(1))): os.symlink(t, os.path.join(out, m.group(1)))
# (a header that is found through such a link includes its neighbours from the folder of the link)
for f in os.listdir(os.path.join(ed, 'JPEG')):
    if not os.path.lexists(os.path.join(out, f)): os.symlink(os.path.join(ed, 'JPEG', f), os.path.join(out, f))
PY
  # (the folders of the files that are put into the program with .incbin, in a header so that no quotes pass through the shell)
  printf '#define PET_ED_DIR "%s"\n#define PET_FONT_DIR "%s"\n#define PET_STUB_DIR "%s"\n' "$ED" "$PORT/fonts" "$SH/loader" > "$O/petdirs.h"
  EDFLAGS="-O2 -w -std=gnu++14 -fno-pie -fdelayed-template-parsing -fms-extensions -fsigned-char -I$SH/include -I$ED -I$O/inc -include $O/petdirs.h"
  for f in "$ED"/*.cpp; do echo "$CXX $EDFLAGS -c $f -o $O/petedit.dir/src/ed/$(basename "${f%.cpp}").o"; done > "$O/cmds.txt"
  for f in "$SH"/*.cpp; do echo "$CXX $EDFLAGS -c $f -o $O/petedit.dir/src/winshim/$(basename "${f%.cpp}").o"; done >> "$O/cmds.txt"
  echo "$CXX $EDFLAGS -c $PORT/src/rt/PlatText.cpp -o $O/petedit.dir/src/rt/PlatText.o" >> "$O/cmds.txt"
  for f in PetCrypto PetZip PetApk PetInflate PetAxml PetExport PetExportC; do
    echo "$CXX -O2 -w -std=gnu++17 -fno-pie -c $EX/$f.cpp -o $O/export/$f.o" >> "$O/cmds.txt"
  done
  # (two processors)
  if ! xargs -P ${JOBS:-2} -I{} sh -c '{}' < "$O/cmds.txt" > "$O/compile.log" 2>&1; then tail -30 "$O/compile.log"; exit 1; fi
  # the constructors of the global objects of the editor are run by the editor itself, after its memory manager: they are collected in a section
  # of their own (the linker gives such a section the symbols __start_petinit_array and __stop_petinit_array)
  for o in "$O"/petedit.dir/src/ed/*.o; do "$TC/bin/llvm-objcopy" --rename-section .init_array=petinit_array "$o"; done
  $CXX -static -fuse-ld=${PETER_LD:-lld} -o "$O/libpetedit.so" "$O"/petedit.dir/src/*/*.o "$O"/export/*.o
  "$TC/bin/llvm-strip" --strip-unneeded "$O/libpetedit.so"
  ls -la "$O/libpetedit.so"
done
