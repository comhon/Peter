#!/bin/bash
# Builds the player of the games for Windows (32 bit, runs on every Windows from XP on) on Linux with MinGW:
#   apt install cmake ninja-build mingw-w64 g++-mingw-w64-i686-posix python3 python3-pip libsdl2-dev     (libsdl2-dev only for the headers)
#   usage: build_runtime_windows.sh [out-dir]       (result: out-dir/windows-x86/peter.exe and SDL2.dll)
# That folder is a part of the "runtimes" folder of the exporter (petmake exe/apk/elf --runtimes DIR).
# SDL2.dll is not a part of this repository: the script takes the official 32 bit build of SDL2 from the Python package pysdl2-dll
# (zlib licence) on PyPI, and makes the import library from its export table.  SDL2_DLL=/path/SDL2.dll and SDL2_INCLUDE=/path/SDL2
# (the headers) can name your own files instead.
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-/tmp/peter-runtimes}
work=${PETER_WORK:-/tmp/peter-win-build}
T=i686-w64-mingw32
mkdir -p "$work" "$out/windows-x86"

dll=$SDL2_DLL
if [ -z "$dll" ]; then
	if [ ! -f "$work/SDL2.dll" ]; then
		mkdir -p "$work/wheel" "$work/x"
		python3 -m pip download pysdl2-dll==2.32.10 --platform win32 --only-binary=:all: --no-deps -d "$work/wheel" -q
		python3 -I -c "import sys,zipfile,glob; zipfile.ZipFile(glob.glob(sys.argv[1]+'/wheel/*.whl')[0]).extract('sdl2dll/dll/SDL2.dll', sys.argv[1]+'/x')" "$work"
		cp "$work/x/sdl2dll/dll/SDL2.dll" "$work/SDL2.dll"
	fi
	dll=$work/SDL2.dll
fi

# import library from the exports of the dll
{ echo "LIBRARY SDL2.dll"; echo EXPORTS
  $T-objdump -p "$dll" | awk '/^\[Ordinal\/Name Pointer\] Table/ {on=1; next} on && /\[ *[0-9]+\]/ {print $NF}'; } > "$work/SDL2.def"
$T-dlltool -d "$work/SDL2.def" -l "$work/libSDL2.a" -m i386

# headers: the ones of the system (libsdl2-dev) with the configuration for Windows
inc=${SDL2_INCLUDE:-/usr/include/SDL2}
[ -f "$inc/SDL.h" ] || { echo "the headers of SDL2 are not in $inc (apt install libsdl2-dev, or set SDL2_INCLUDE=/path/to/SDL2)" >&2; exit 1; }
rm -rf "$work/include"; mkdir -p "$work/include"
cp -r "$inc" "$work/include/SDL2"
cat > "$work/include/SDL2/SDL_config.h" <<'EOT'
/* the settings of SDL for the programs that use it on Windows (only what the headers need) */
#ifndef SDL_config_h_
#define SDL_config_h_
#include "SDL_platform.h"
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STDARG_H 1
#define HAVE_STDDEF_H 1
#define HAVE_STDINT_H 1
#define HAVE_STRING_H 1
#define HAVE_CTYPE_H 1
#define HAVE_MATH_H 1
#define HAVE_FLOAT_H 1
#define HAVE_SIGNAL_H 1
#define HAVE_MALLOC_H 1
#define HAVE_MEMORY_H 1
#define HAVE_LIBC 1
#endif
EOT

cmake -S "$here/.." -B "$work/build" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$here/mingw32.cmake" -DPET_BACKEND=sdl2 \
	-DSDL2_INCLUDE_DIR="$work/include/SDL2" -DSDL2_LIBRARY="$work/libSDL2.a" -DPET_EDITOR=OFF -DCMAKE_BUILD_TYPE=Release
ninja -C "$work/build" peter
$T-strip -o "$out/windows-x86/peter.exe" "$work/build/peter.exe"
cp "$dll" "$out/windows-x86/SDL2.dll"
ls -l "$out/windows-x86"
