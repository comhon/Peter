# Peter, the portable port

A port of the Peter 2.50 programming environment (Petr Němeček's visual language for children and its player) to C++17
that does not use any Win32 library or emulation of it: the code talks to a small platform interface
(`src/rt/Plat.h`) with backends for Linux, Windows and Android.

Status: the **runtime** runs headless, with SDL2 (Linux, Windows) and as an Android app; the **editor** (all of it, 67,000 lines of the original)
runs on Linux and in the Android app on a shim of the Windows API, makes stand-alone programs (EXE, ELF, APK) and teaches Peter with lessons (English, Czech).
What has and has not been run on real devices is listed at the end of `docs/EDITOR.md`.

* `docs/PORTING.md`: the plan, the decisions and the state of the runtime (3D, sound, controls, skins, backends, tests);
* `docs/EDITOR.md`: the editor: the shim, the remote protocol, build on Linux/Windows/Android, Make a program, the lessons and how to write one.

The original sources (Visual C++ 6, Win32) are untouched on the `main` branch (`Peter250src/`); here they were moved with `git mv` to `src/rt` (the
runtime) and `src/ed` (the editor), so that `git blame -C` and `git log --follow` follow them.

Build: `cmake -S port -B build -G Ninja -DPET_BACKEND=sdl2 && cmake --build build` (the player `peter`); with `-DPET_EDITOR=ON -DCMAKE_CXX_COMPILER=clang++` also `petedit`;
the Android app: `sh port/android/build.sh`. The programs, help files and data of the original distribution are not part of this repository.
