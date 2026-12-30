# Peter, the portable port

A port of the Peter 2.50 programming environment (Petr Němeček's visual language for children and its player) to C++17
that does not use any Win32 library or emulation of it: the code talks to a small platform interface
(`src/rt/Plat.h`) with backends for Linux, Windows and Android.

Status: **work in progress, the runtime does not run yet.**  See `docs/PORTING.md` for the plan, the decisions and the state
of every source file.  The original sources (Visual C++ 6, Win32) are untouched on the `main` branch (`Peter250src/`); here they were moved with `git mv` to `src/rt` (the runtime) and `src/ed` (the editor), so that blame and diff follow them.

Build (what compiles so far): `cmake -S port -B build && cmake --build build`.
