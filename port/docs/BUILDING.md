# Building Peter

How to build the portable port of Peter on every platform, what you need for it, and how much of it has actually been run.
Short version for a desktop: **Linux (or WSL2 on Windows)** is the tested way; read "Quick start" first.

Sources: `git clone https://github.com/comhon/Peter && cd Peter && git checkout port`.  The programs, help files and data of the original
distribution are not part of the repository: you need your own Peter programs (`*.EXE` made by Peter) to try the player.

## What there is to build

| Target | What it is | Where it builds | State |
|---|---|---|---|
| `peter` | the player of programs (a window, keyboard, mouse, sound, hardware 3D through SDL2) | Linux, Windows (MinGW) | Linux: built and run. Windows: cross-compiled and linked, **never run** |
| `peterrt` | the same runtime without a window (virtual time, scripted input, PPM dumps); the runner of the tests | Linux, any | built and run (this is what the tests use) |
| `petedit` | the editor (the original 67,000 lines on a shim of the Windows API) | Linux (needs clang) | built and run; Android runs it as a process of the app |
| `petmake` | makes a separate program (EXE, ELF, APK) from a Peter program | Linux (library `petexport` is plain C++17) | built and run |
| `libpeter.so` and the app | the Android app (library of programs, player, editor, lessons) | Linux with the Android SDK and NDK | built, signed, run on a phone (Android 5.0+, tested on Android 17) |
| `peteredit.exe` | the editor for Windows (the original code, not the shim) | cross build on Linux, or the original Visual C++ 6 project | linked, **never run** |

Tested with: Ubuntu 24.04, cmake 3.28, Ninja 1.11, clang 18 (the editor), g++ 13, SDL2 2.30, Python 3.13, JDK 21, Android SDK build-tools 34/35,
platform android-28, NDK r21e (21.4.7075529).

## Quick start (Linux, or Windows with WSL2)

    sudo apt install build-essential cmake ninja-build clang pkg-config python3 libsdl2-dev
    cmake -S port -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DPET_BACKEND=sdl2
    cmake --build build
    build/peter /path/to/PROGRAM.EXE

That builds the player `peter` and the tool `petmake` into `build/`. Window, keyboard, mouse and sound work; the window can be resized (the picture is scaled).
Environment variables of the player: `PETER_GL=compat|core|es` chooses the kind of the OpenGL context for 3D (default: compatibility, then core, then ES),
`PETER_GL=off` is the software renderer only, `SDL_AUDIODRIVER=dummy` is no sound, `PETER_SDLDEBUG=1` traces the events.

**Windows 11 / recent Windows 10:** install WSL2 with Ubuntu (`wsl --install` in PowerShell), start Ubuntu, run the commands above; windows of Linux
programs (WSLg) open on the Windows desktop with sound. Your Windows files are in `/mnt/c/...`. This is the same Linux build that was tested here.

### The editor (Linux)

    cmake -S port -B build -G Ninja -DPET_EDITOR=ON -DPET_ED_SDL2=ON -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target petedit
    build/petedit                    # a window; PETER_ED_HEADLESS=1 is the editor without a window

Clang is required (the sources are written for the compiler of 1998 and need `-fdelayed-template-parsing -fms-extensions`). The editor is linked `-no-pie`
because its memory manager keeps addresses in 32 bits. Run cmake again when a `.cpp` is added (the sources are found with `file(GLOB)`). Programs of the user
are in `Program/` in the folder where the editor runs. More in `EDITOR.md`.

### The tests

    cmake -S port -B build-headless -G Ninja && cmake --build build-headless      # the default backend is headless: peterrt
    PETER_FRAMES=200 PETER_DUMP=/tmp/pic build-headless/peterrt PROGRAM.EXE        # no window, 200 frames, pictures in PPM

`PETER_INPUT=script` feeds keys and the mouse, `PETER_TIME=seconds` fixes the date and time (two runs then give identical pictures), `PETER_GL=es|core|compat|off`
chooses the 3D renderer. The full list is in `PORTING.md` (Tests). The Android backend can be tested on a PC without a phone with the host
`androidhost` (`-DPET_BACKEND=android-host`; it needs the headers of the NDK: `tools/androidhost/`).

If SDL2 is not found: `-DSDL2_INCLUDE_DIR=<dir>/include/SDL2 -DSDL2_LIBRARY=<path>/libSDL2.so`.

## Windows

The original editor and runtime were written for Windows (Visual C++ 6); the port adds backends so that nothing needs a Win32 library. Three ways, from the safest:

1. **WSL2** (above): the tested Linux build in a window on your desktop.
2. **MSYS2 / MinGW-w64, natively** (not tried by the author; the CMake files have a MinGW branch, which the cross build below uses). Install MSYS2, open the
   "MSYS2 MINGW64" shell (or "MINGW32" for a 32-bit program that also runs on old Windows):

       pacman -S --needed mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-SDL2
       cmake -S port -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DPET_BACKEND=sdl2
       cmake --build build
       build/peter.exe PROGRAM.EXE

   (For 32 bits the packages are `mingw-w64-i686-*`.) The player is linked statically and needs only `SDL2.dll` next to it; it has no console window. If it does not
   build, send the first error: the code is clean for 64 bits (Linux x86_64 and Android arm64 run it), so what is left are the details of the MinGW headers.
3. **Cross build on Linux** (done up to the link): `tools/build_runtime_windows.sh [out-dir]` makes the 32-bit `peter.exe` and takes SDL2.dll from the Python
   package `pysdl2-dll` (needs `mingw-w64 g++-mingw-w64-i686-posix python3-pip libsdl2-dev`), and `tools/build_editor_windows.sh [runtime.exe]` makes the
   original editor `peteredit.exe` with clang and MinGW (the runtime is carried inside it as a resource, as in the original, to make the EXE of a game).
   **Neither exe was ever run on Windows** (there is no Windows machine in the development environment), so please try them and report.

The original Visual C++ 6 project of the editor is `src/ed/Peter.dsp`. MSVC is not supported for the new runtime (the build uses GCC/clang options).
The editor `petedit` (the shim of the Windows API) is for Linux and Android only; on Windows use the original editor above.

## macOS

Not tried. The `sdl2` backend is portable C++ and should build with Homebrew (`brew install cmake ninja sdl2`, then the Quick start commands). Expect small
problems: the fonts are embedded with the GNU assembler directive `.incbin`, whose symbol names differ on Mach-O. The editor is Linux and Android only.

## Android

The app is built by a script (no Gradle, no downloads from Maven):

    export ANDROID_HOME=$HOME/android-sdk          # the SDK: build-tools (aapt2, d8, zipalign, apksigner), platforms/android-28 or newer
    export ANDROID_NDK=$ANDROID_HOME/ndk/21.4.7075529   # NDK r21 (default: the newest in $ANDROID_HOME/ndk)
    sudo apt install cmake ninja-build zip python3 openjdk-21-jdk
    sh port/android/build.sh                       # result: /tmp/peter-android/peter.apk

It builds the runtime for `arm64-v8a` and `armeabi-v7a` (`ABIS="arm64-v8a"` is faster), the editor (`build_editor.sh`), the lessons, packs and signs the APK.
`BUILD=<dir>` changes the output folder. Install with `adb install -r /tmp/peter-android/peter.apk` or copy the file to the phone.

**The signing key.** Without one the script makes a key for tests (an app signed with it cannot be updated by a build with another key). Make your own once and
never put it into the repository:

    keytool -genkeypair -keystore ~/peter.jks -alias peter -keyalg RSA -keysize 2048 -validity 10000
    export PETER_KEYSTORE=$HOME/peter.jks PETER_KEYSTORE_PASS=... PETER_KEY_ALIAS=peter

To let the app also make Windows and Linux programs, build those runtimes first and point `PETER_RUNTIMES_SRC` at a folder with `windows-x86/` and `linux-x86_64/`
(`tools/build_runtime_windows.sh` makes the first). Build the app from a **clean** tree (`git status`), so that the version in the APK says what is in it. The version
is in `port/android/AndroidManifest.xml`.

## Troubleshooting

* `SDL2 not found`: install `libsdl2-dev` (Linux), the SDL2 package of MSYS2, or give `-DSDL2_INCLUDE_DIR` and `-DSDL2_LIBRARY`.
* `the editor needs clang`: pass `-DCMAKE_CXX_COMPILER=clang++`.
* A program does not start or the window stays black: run it with `PETER_GL=off` (software 3D) and `PETER_SDLDEBUG=1`.
* No sound: `SDL_AUDIODRIVER=pulseaudio` (or `alsa`), or on a server `SDL_AUDIODRIVER=dummy`.
* The Android build says `ANDROID_HOME` is missing: it is the folder that contains `build-tools/`, `platforms/` and `ndk/`.
