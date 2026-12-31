# Cross compiling the runtime for 32 bit Windows with MinGW (Linux host):
#   cmake -S port -B build-win -G Ninja -DCMAKE_TOOLCHAIN_FILE=port/tools/mingw32.cmake -DPET_BACKEND=sdl2 \
#         -DSDL2_INCLUDE_DIR=<SDL2 headers> -DSDL2_LIBRARY=<import library of SDL2.dll> -DPET_EDITOR=OFF
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR i686)
set(CMAKE_C_COMPILER i686-w64-mingw32-gcc-posix)
set(CMAKE_CXX_COMPILER i686-w64-mingw32-g++-posix)
set(CMAKE_RC_COMPILER i686-w64-mingw32-windres)
set(CMAKE_FIND_ROOT_PATH /usr/i686-w64-mingw32)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
