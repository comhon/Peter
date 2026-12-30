# The editor

The editor of Peter 2.50 (about 67,000 lines of C++ for Win32, the `Peter` program that edits the icons, maps, sprites, sounds,
music and the program of a game) is ported the same way as the runtime: the original files are moved with `git mv` into
`port/src/ed` and kept as they are; everything the port needs is added next to the original lines.

## What the user asked for

* the editor works on Windows (the original), on Linux and in an Android app, from the same sources;
* the Android editor is a real modern app (Material 3) and it can also build apps;
* **a lesson mode**: the user learns Peter step by step inside the app, like in other apps with a tutorial; the lessons follow
  the topics of the help, they teach every feature, and each example game is a separate lesson program the user chooses and builds;
* **"Make a program"**: the editor makes a stand-alone program of the game for **Windows (EXE)**, **Android (APK)** and **Linux (ELF)**;
* the diff to the original must stay readable (`git blame -C`, `git log --follow`).

## Diff friendliness (rules)

1. Moves are separate commits that change nothing but the path (git shows them as 100 % renames):
   `3422ccf` Peter250src to `port/src/ed`, then the JPEG library, then the case of file names (`JPEG.H` to `JPEG.h`,
   `Progcol` to `ProgCol`) because Linux file systems care and the original includes do not agree with the names.
2. Original files are Windows-1250 with CRLF line ends and stay so (`port/.gitattributes` says `* -text`). Do not run them through a
   tool that changes the encoding or the line ends. `tools/` has no helper for it; edit them with a binary-safe script.
3. Original lines are never changed. What the port needs is **added**: `#ifdef PET_WIN32_ORIGINAL` original `#else` port `#endif`
   (the macro is never defined, so the original lines stay in the file as a reference and the port branch is used), or
   `#ifndef PET_WIN32_ORIGINAL` for a pure addition. A change is therefore always a block of added lines.
4. New code goes to new files (`Plat*.cpp`, the Windows shim, the Android UI, `tools/`), not into the original ones.
5. The check: `git diff -M --stat main HEAD -- port/src/ed` has to show renames and insertions, hardly any deletions.

## State

**E0 - the original editor builds for Windows.** All 36 sources compile with clang in the mode of the old Visual C++
(`-fdelayed-template-parsing -fms-extensions`) against the MinGW headers, the resources compile with `windres`
(`tools/winrc.py` makes a copy of `Resource.rc` that a Linux `windres` reads), and the editor links to `peteredit.exe`
(`tools/build_editor_windows.sh`). It could not be run here (no working Wine), so this is "compiles and links", not "tested".
What had to be added to the original files:

* 15 places where the old compiler let a loop variable live after its loop (`for (int i ...)` and `i` used below):
  an `int i;` is added in the port branch;
* `CBufText::MultiText(int)` got a non-const twin (the old compiler took the const one, a modern one finds it ambiguous);
* `Main.cpp`: the program had its own start-up code in place of the one of the C runtime (own sections for the constructors,
  own entry `WinMainCRTStartup`); the port branch uses the normal start-up and a `WinMain` that calls the same function.

The editor carries the runtime inside as a resource, because that is how it makes the exe of a game; `winrc.py` takes the path of the
ported runtime for Windows and puts it in place of the three loaders of the original project.

## Architecture

The editor consists of two kinds of files.

* **Data and logic** (the buffers `Buf*.cpp`, `Compress`, `File`, `Memory`, `ProgFile`/`ProgExp`/`ProgLib` for reading and writing,
  the undo buffer): little or no Win32; they build everywhere as soon as the basic types are there.
* **Windows user interface** (`MainFrm`, `Prog*`, `Edit*`, `Select`, dialogs of `Resource.rc`): about 700 call sites of Win32
  (`SendMessage` 214, `SelectObject`, `GetDC`, `DialogBoxParam` 20, `mciSendCommand` 20 ...).

The plan keeps one set of sources, with a **Win32 shim** (`WinShim`) under the user interface files: a header that supplies the
types and the subset of GDI, windows, messages, menus, dialogs (from the same `Resource.rc`) and common controls that the
editor uses, on top of our software surface and `Widget`. On Windows the shim is not used and the real API is. That keeps the
original code readable and diffable, at the price of writing the shim. On Android the shim draws into the surface of the app and
the chrome of the app (menus, dialogs, the tutorial) is native Material 3 Java, talking to the same editor core through JNI.
The data layer is done first, because it needs no shim and it already gives a tool that is useful (loading, converting and saving
programs, checking that a load/save round trip keeps the bytes).

## Make a program (EXE, APK, ELF)

The original editor makes an exe like this (`ProgFile.cpp`, `SaveLoader`): it copies a **loader** (a runtime exe kept as a
resource of the editor, in a full and a small variant, chosen from the functions the program uses), puts the icon in it and
appends the compressed program. The port keeps that and adds two more targets:

| Target | Runtime inside | Program | Notes |
|--------|----------------|---------|-------|
| Windows EXE | runtime for Windows (the original loader mechanism) | appended to the exe | works the same on Windows, Linux (SDL2/Wine-less tools) and Android |
| Linux ELF | runtime built for Linux (`-DPET_BACKEND=sdl2`) | appended to the executable, read back from `/proc/self/exe` | x86-64 and arm64 variants |
| Android APK | a template APK (`android/`) | stored as an asset of the APK | the editor changes the package name, label and icon, and signs the APK (apksigner v1+v2 scheme; keys are the user's own, created by the editor and kept in the private folder of the app, never in the repository) |

The runtimes are shipped next to the editor (Windows and Linux) or inside the app (Android), in a folder `runtimes/`; the editor
shows which targets it can make on this machine. The program format is the same for all targets; the runtime finds its program
at the end of its own file (ELF, EXE) or in the assets (APK). Not in the repository: signing keys, anything made from the user's
own games.

## Lessons (learning mode)

The editor has a lesson mode, shown in the app as a path of lessons ("Learn Peter") and as a command in the other editors:

* the lessons follow the order of the topics of the help: the basics (icons, the plane, the program, running it), then the
  groups of the program (numbers, logic, text, icons, sprites, sounds, music, the plane, files, 3D, the network ...);
* every lesson has a goal, a short text, and **steps** that the user does in the real editor; the app points at the right button,
  waits for the action, checks the result (the state of the program is compared with the expected one), and gives a hint on request;
* **each example game is its own lesson program**: the user picks it in the list, builds it step by step from the first icon to the
  finished game, and runs it; the lesson says which feature of Peter each part of the game uses;
* progress is saved, lessons can be repeated, and a lesson can be skipped to see the finished result;
* the lesson texts are **written for this app** (they follow the structure of the help, they do not copy it) and are translated like
  the other texts of the editor (English and Czech first);
* the finished example programs of the original distribution are **not bundled**; the lessons build the games from scratch. A
  user who has the original examples can open them from a folder of their own.

The lessons are data (a text file per lesson, steps as small records: "open this dialog", "choose this function", "the program
now contains this"), so they can be written and tested without touching the user interface code: a test replays the steps of a
lesson on the headless editor core and checks that the result runs.

## Milestones

| | Milestone | Done when |
|---|---|---|
| E0 | the original editor builds for Windows | links (done); runs on Windows (needs a Windows machine) |
| E1 | data layer on Linux | `Buf*`, `ProgFile`, `Compress`, `File`, `Memory` build with the plain compiler; a tool loads a program, saves it and the bytes are the same; the runtime loads what the editor saved |
| E2 | Win32 shim | the editor user interface files compile on Linux against the shim |
| E3 | editor on SDL2 / headless | the editor opens, draws the program and the icon editor, and a test script clicks through it (screenshots go to a folder that is not committed) |
| E4 | Android editor | Material 3 app: project list, program editor, icon/map/sprite/sound/music editors with touch, run in the runtime |
| E5 | Make a program | EXE, ELF and APK targets, tested by running the result |
| E6 | Lessons | the lesson engine, the first lessons, one example game per lesson program, the replay test |
| E7 | polish | all lessons, translations, the guide of the app |
