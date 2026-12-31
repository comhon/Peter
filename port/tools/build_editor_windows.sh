#!/bin/bash
# Builds the editor for Windows (32 bit) on Linux with clang and the MinGW headers and libraries.
# On Windows itself the original project (src/ed/Peter.dsp, Visual C++ 6) or CMake with MinGW does the same.
#   apt install clang mingw-w64 g++-mingw-w64-i686-posix
#   usage: build_editor_windows.sh [runtime.exe]     (result: /tmp/peteredit-win/peteredit.exe)
# The editor makes game exes from the runtime that it carries inside as a resource; runtime.exe is that runtime
# (a ported runtime built for Windows); without it a placeholder is carried and only the editor itself works.
set -e
here=$(cd "$(dirname "$0")" && pwd)
ed=$here/../src/ed
out=${PETER_EDITOR_OUT:-/tmp/peteredit-win}
T=i686-w64-mingw32
GCCINC=$(ls -d /usr/lib/gcc/$T/*-posix/include/c++ | head -1)
mkdir -p "$out"
loader=$1
if [ -z "$loader" ]; then loader=$out/runtime-placeholder.exe; printf 'MZ' > "$loader"; fi
cd "$ed"
for f in *.cpp; do
	LC_ALL=C clang++ --target=$T --sysroot=/usr/$T -isystem /usr/$T/include -isystem $GCCINC -isystem $GCCINC/$T \
		-c -O1 -w -fdelayed-template-parsing -fms-extensions -fsigned-char -std=gnu++98 -DWIN32 -D_WINDOWS -I. \
		"$f" -o "$out/${f%.cpp}.o" &
	while [ "$(jobs -r | wc -l)" -ge 2 ]; do sleep 0.2; done
done
wait
# the library of the exports (EXE, APK, ELF; "Make a program") is plain C++17
for f in "$here"/../src/export/PetCrypto.cpp "$here"/../src/export/PetZip.cpp "$here"/../src/export/PetApk.cpp "$here"/../src/export/PetInflate.cpp \
		"$here"/../src/export/PetAxml.cpp "$here"/../src/export/PetExport.cpp "$here"/../src/export/PetExportC.cpp; do
	$T-g++-posix -std=c++17 -O2 -c "$f" -o "$out/exp_$(basename "${f%.cpp}").o"
done
python3 -I "$here/winrc.py" Resource.rc Res "$out/Resource.rc" "$loader"
$T-windres --target=pe-i386 -I . -i "$out/Resource.rc" -o "$out/res.o"
$T-g++-posix -mwindows -static -o "$out/peteredit.exe" "$out"/*.o \
	-lkernel32 -luser32 -lgdi32 -lwinspool -lwinmm -lcomdlg32 -lcomctl32 -ladvapi32 -lshell32 -luuid -lole32
ls -l "$out/peteredit.exe"
