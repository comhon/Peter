# The editor

The editor of Peter 2.50 (about 67,000 lines of C++ for Win32: the `Peter` program that edits the icons, maps, sprites, sounds,
music and the program of a game) is ported the same way as the runtime: the original files were moved with `git mv` into
`port/src/ed` and are kept as they are; everything the port needs is added next to the original lines. The same sources
build the editor for **Windows** (as the original), **Linux** and **Android** (an app that runs the editor as a process of its own).

This file is the guide: what is where, how to build and test every platform, how the Android app talks to the editor, how
"Make a program" works and how to write a lesson. `PORTING.md` is about the runtime and the decisions that both parts share.

## What the user asked for

* the editor works on Windows (the original), on Linux and in an Android app, from the same sources;
* the Android editor is a real modern app (Material 3 look of the app, the editor itself keeps the look of the original) and it can also build apps;
* **a lesson mode**: the user learns Peter step by step inside the app, like in other apps with a tutorial; the lessons follow
  the topics of the help, they teach the features, and the example games are built as lesson programs that the user chooses;
* **"Make a program"**: the editor makes a stand-alone program of the game for **Windows (EXE)**, **Android (APK)** and **Linux (ELF)**; the title of the application is the name of the main function (the title of the window of the program; the name of the file when it has none) and its icon is the icon of the main function; an APK shows the title in the language of the phone (*Ants* on an English phone, *Mravenci* on a Czech one: every language that the name has a text in gives its own, the others show the English one) unless the title is changed in the dialog;
* the dialogs of the programs (for example the start-up and settings windows of a game) can use a skin, Material on Android (see "Skins" in `PORTING.md`; the editor itself keeps the look of the original);
* the diff to the original must stay readable (`git blame -C`, `git log --follow`).

## Diff friendliness (rules)

1. Moves are separate commits that change nothing but the path (git shows them as 100 % renames):
   `3422ccf` Peter250src to `port/src/ed`, then the JPEG library, then the case of file names (`JPEG.H` to `JPEG.h`,
   `Progcol` to `ProgCol`) because Linux file systems care and the original includes do not agree with the names.
2. Original files are Windows-1250 with CRLF line ends and stay so (`port/.gitattributes` says `* -text`). Do not run them through a
   tool that changes the encoding or the line ends: edit them with a script that works on bytes (read and write as latin-1, keep `\r\n`).
   Our own files (the shim, the export library, the Android app, the tools, the new editor files `ProgMake.*`, `ProgDump.cpp`,
   `cp1250.inc`) are UTF-8 with LF; `TextMake.inc` is cp1250/CRLF like the other `Text*.inc` files.
3. Original lines are never changed. What the port needs is **added**: `#ifdef PET_WIN32_ORIGINAL` original `#else` port `#endif`
   (the macro is never defined, so the original lines stay in the file as a reference and the port branch is used), or
   `#ifndef PET_WIN32_ORIGINAL` for a pure addition. A change is therefore always a block of added lines.
4. New code goes to new files (the shim, `ProgMake.cpp`, `ProgDump.cpp`, the Android app, `tools/`), not into the original ones.
5. The one mechanical exception: `long` became `LONG` (32 bits) in the editor, one commit (`d1b778a`) that
   `.git-blame-ignore-revs` lists, so `git blame --ignore-revs-file .git-blame-ignore-revs` skips it (GitHub does it by itself).
6. The check: `git diff -M --stat main HEAD -- port/src/ed` shows renames and insertions, hardly any deletions.

## Layout

    port/src/ed/          the editor (original files + our additions)
        ProgMake.cpp/.h   "Make a program" (the dialog and the call of the export library)
        ProgDump.cpp      the state of the open program as a text file (used by the lessons and the tests)
        cp1250.inc        the table cp1250 -> UTF-8 for the names in the dump
        TextMake.inc      the texts of the new dialog (English, Czech)
    port/src/winshim/     the shim: the part of the Windows API that the editor uses, on a small plain interface (see below)
    port/src/export/      the export library `petexport` and the tool `petmake` (EXE, ELF, APK; no operating system calls but files)
    port/android/         the Android app (Java + NDK build scripts), `lessons/` the lesson files, `test/` the Java host test
    port/tools/           `edremote.py` (test driver of the editor), `genlessons.py` (lessons compiler), `genwinres.py`, `genwinconsts.py`,
                          `genwinapi.py`, `genwinstubs.py` (generators of shim tables from the original headers and resources),
                          `winrc.py`, `build_editor_windows.sh`, `build_runtime_windows.sh`
    port/editor.cmake     the editor for Linux (`-DPET_EDITOR=ON`, clang); `export.cmake` the export library and `petmake`

## The shim (how one set of sources runs on three systems)

The editor consists of two kinds of files.

* **Data and logic** (the buffers `Buf*.cpp`, `Compress`, `File`, `Memory`, `ProgFile`/`ProgExp`/`ProgLib` for reading and writing,
  the undo buffer): little Win32. The memory manager (`Memory.cpp`) is the original one (own pages, 32-bit addresses); the port
  keeps it, so on 64-bit systems the editor must live in the low 4 GB (see "Linux" below). Handles of the shim are below 4 GB too.
* **User interface** (`MainFrm`, `Prog*`, `Edit*`, `Select`, the dialogs of `Resource.rc`): about 700 call sites of Win32
  (`SendMessage`, GDI, `DialogBoxParam`, `mciSendCommand` ...).

The user interface files are compiled unchanged against `src/winshim`, which supplies the types, the subset of GDI, windows,
messages, timers, menus, dialogs (made from the **same `Resource.rc`**; `tools/genwinres.py` makes `WinResData.inc`), the common controls
(tree view, list view, tab, toolbar, status bar, edit, combo boxes, owner-drawn lists ...), the clipboard, the file dialogs, the
file system calls (Windows paths and file names that ignore case) and the sound/MCI stubs. On Windows the shim is not used; the real
API is (`build_editor_windows.sh`, or the original Visual C++ project).

The shim has two layers on purpose:

* the **plain interface** (`WinCore.h`, functions `PetUi*`, `PetShell*`): a screen (pixels), input events, a clipboard, a title, the
  keyboard request, the file the user gets (`SHARE`), the start of a program (`RUN`);
* the **Windows-styled layer** above it (`WinApi.h` and the `Win*.cpp`): `HWND`, `WM_*`, `SendMessage`... The names stay Windows-styled for
  now so that the original code compiles unchanged; code written for the port (`ProgMake`, `ProgDump`, the Android app) uses the
  plain interface directly. If a later "universal" branch drops the Windows names, only this thin layer changes.

Backends of the plain interface (`WinUi.cpp`, `WinUiRemote.cpp`):

| Backend | Chosen by | Used for |
|---|---|---|
| headless, scripted | `PETER_ED_HEADLESS=1` or no SDL2; script `PETER_ED_SCRIPT=file` (commands `click`, `drag`, `key`, `text`, `shot` ...; `PETER_ED_OUT` is the folder of the pictures, `PETER_ED_SIZE=WxH`) | tests on a computer without a display |
| SDL2 | `-DPET_ED_SDL2=ON`, default when it is built in | a window on Linux (`PETER_ED_NOFRAME=1` = no own title bar) |
| remote | `PETER_ED_REMOTE=<frame file>` | the Android app, and `tools/edremote.py` (the test driver) |

### The remote protocol (editor process <-> Android app)

The app starts the editor as a process (`libpetedit.so`, an executable with the name of a library; see "Android"), writes commands to its standard
input and reads messages from its standard output. The screen is a file of frames (`PETER_ED_FRAME`; a header of 64 bytes `PETF`, version, width, height, stride,
sequence number, then the pixels R,G,B,255) that the app maps into memory.

    input (one command per line)          output
    r W H            size of the screen        F SEQ W H     a new frame is in the file
    m X Y | d X Y B | u X Y B  mouse           T TEXT        the title
    w X Y N          wheel                     K 1|0         the on-screen keyboard is wanted
    k VK MODS D      key (MODS 1 shift, 2 ctrl, 4 alt)    B BASE64     text for the clipboard
    c CODE           a character               RUN PATH      start the program (F5)
    C BASE64         clipboard of the system   SHARE PATH    give the file to the user (exports)
    x ID             a command (menu id)       CUR N         cursor shape
    q                quit                      DUMP PATH     the state of the program (answer to command 22200)

The commands that exist only for the app are in `resource.h`: `IDN_MAKEPROG` 22000 (the Make a program dialog), `IDN_DUMPPROG` 22200
(write the state, `ProgDump.cpp`), `IDN_REFRESHLIST` 22201 (read the folder of programs again, for example after the app imported a program).
In the remote mode the main window of the editor fills the whole screen without the frame of a window (the app has its own bar), and follows every later `r` (rotation, the lesson panel opening); `PETER_ED_NOFRAME=0` brings the old window look back (the test scripts of the garden lesson were recorded that way).
A touch is the left mouse button; "press and hold" in the app sends the right button (so the right-drag copy of Peter works on a touch screen).
Because the shim copies Windows, a click on the label of the selected item in a tree starts renaming it (after the double click time; a
double click opens the item instead), and F2 renames too.

### Environment variables of the editor

| Variable | Meaning |
|---|---|
| `PETER_ED_REMOTE`, `PETER_ED_FRAME` | remote backend (see above) |
| `PETER_ED_HEADLESS`, `PETER_ED_SCRIPT`, `PETER_ED_OUT`, `PETER_ED_SIZE`, `PETER_ED_NOFRAME` | headless backend, size, title bar |
| `PETER_ED_DUMP` | the file of the state dump (default `$TMPDIR/peter-editor.dump`) |
| `PETER_PLAYER` | the program that runs a game when Start is pressed (default `peter` next to the editor, then in the path) |
| `PETER_RUNTIMES` | the folder of the runtimes for Make a program (default `runtimes` next to the program) |
| `PETER_KEY` | the key file of the author for APKs (default `~/.peter/android.key`) |
| `PETER_ED_SKIN` | the look of the windows of the shim: `material` (dark, the default), `material-light`, `classic` (the old Windows look). The metrics are the same in all of them (the scripted lessons and tests click at the same places); the app sets it from its theme |
| `PETER_ED_ICONS` | the icons of the tool bar in the Material look: `mono` (one colour, the default), `material` (coloured), `classic` (the original pixel pictures of Peter). The Material icons are vectors drawn at any size (`src/winshim/WinIcons.cpp`, data `WinIconData.inc` made by `tools/genicons.py` from the glyphs of Material Icons, Apache-2.0, see `fonts/LICENSE-MaterialIcons.txt`); the pictures of the elements, the painting tools and the flags stay as they were drawn. The Android app sets it from Settings, Editor, Icons of the editor |
| `libpetedit --make-key FILE [NAME]` | not a variable: makes a new key of the author (what the settings of the Android app use) and ends |
| `HOME`, `TMPDIR` | where the editor keeps its settings, programs (`Program/`) and temporary files |

## Build and run

### Linux

    # clang is needed: the sources are written for the compiler of the year 1998 (`-fdelayed-template-parsing -fms-extensions`)
    cmake -S port -B build -G Ninja -DPET_EDITOR=ON -DPET_ED_SDL2=ON -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target petedit           # run cmake again when a .cpp file is added (the sources are found by file(GLOB))
    build/petedit                                  # a window (SDL2); PETER_ED_HEADLESS=1 for no window

The editor is linked `-no-pie` (the memory manager keeps addresses in 32 bits; `petinit.ld` makes the editor run the constructors of its
global objects itself, in the order of the original). The programs of the user are in `Program/` in the folder where the editor runs.

### Windows

The original Visual C++ 6 project is `src/ed/Peter.dsp`. On Linux, `tools/build_editor_windows.sh [runtime.exe]` cross compiles and links
`peteredit.exe` with clang and MinGW; the runtime for Windows (`tools/build_runtime_windows.sh`) is carried inside the editor as a
resource, as in the original, to make the EXE of a game. **The Windows exe of the editor and of the runtime were compiled and linked, but never run**
(there is no working Wine and no Windows machine in the development environment): they need a test on a real Windows.

### Android

`sh port/android/build.sh` (see `PORTING.md` for the environment) builds everything in one go: the runtime libraries, the game template
APK, the editor (`build_editor.sh`: `libpetedit.so` for arm64-v8a and armeabi-v7a, a **static** executable at a fixed low address, because the editor needs the low 4 GB and
Android does not run position dependent dynamic executables), the lesson file (`genlessons.py`), and signs the app with the key from `PETER_KEYSTORE`.
The runtimes for Windows and Linux (`$PETER_RUNTIMES_SRC/{windows-x86,linux-x86_64}`) are copied into `assets/runtimes/` when they exist, so the app can make EXE and ELF files too.

The app (`io.github.comhon.peter`): `MainActivity` (the library of programs; a button opens the editor), `EditorActivity` + `EditorHost` + `EditorView`
(the process, the protocol and the picture of the screen; the editor draws at a virtual size and the view scales it, so the zoom makes targets bigger for a finger), `LessonsActivity` +
`LessonPanel` + `Lessons` + `LessonCheck` (the learning mode), `ShareProvider` (gives the exported files to the share sheet; it refuses `*.key`).
The editor's `Start` runs the program in `PlayerActivity` like any other program of the library.

## Make a program (EXE, APK, ELF)

The original editor makes an exe like this (`ProgFile.cpp`, `SaveLoader`): it copies a **loader** (a runtime exe kept as a
resource of the editor, in a full and a small variant, chosen from the functions the program uses), puts the icon in it and
appends the compressed program. The port keeps that and adds two more targets. The dialog is **Program -> Make a program** (`ProgMake.cpp`,
`IDN_MAKEPROG`); the work is done by the library `src/export` (`PetExportRun`, C interface for the old-style sources), which `petmake` uses too:

    petmake exe|elf|apk PROGRAM.exe -o OUT [--runtimes DIR] [--name TITLE] [--label LANG=TITLE]... [--package ID] [--key FILE]
    petmake key FILE [AUTHOR]          # makes the key of the author for APKs
    petmake sign in.apk out.apk KEY    # signs an APK (v1 JAR + v2 scheme)
    petmake extract PROGRAM.exe OUT    # the data of the program alone

| Target | Runtime inside | Program | Notes |
|--------|----------------|---------|-------|
| Windows EXE | `runtimes/windows-x86/peter.exe` (+ `SDL2.dll` next to it) | appended to the exe: data + length + `PetPrg\1\2` | |
| Linux ELF | `runtimes/linux-x86_64/peter` | appended the same way, read back from `/proc/self/exe` | |
| Android APK | template `runtimes/android/peter-game.apk` | an asset of the APK | the library changes the package name, puts the titles in the string resource `game_label` (one for each language of `android/game-locales.txt`, in `resources.arsc`), puts the icon in, and signs (v1 + v2 scheme; checked with apksigner, it verifies) with the user's key |

The runtime finds its program at the end of its own file (EXE, ELF) or in the assets (APK). **Keys:** the key is made by the editor the first time (a text file
`PeterApkKey 1 ...`), kept in the private folder of the user (`~/.peter/android.key`, on Android in the private files of the app) and never
in the repository; losing it means an app that cannot update an earlier one. The Android app has the key in its settings (a section *Signing key*: the name, the date
and the fingerprint of the key; make a new one; save a copy into a file chosen by the user, for example in Downloads; load a copy; replacing a key asks first, because
Android refuses an update that is signed with another key). The dialog lists the targets whose runtime exists and says what is missing.
Not in the repository: keys, anything made from the user's own games.

## The state of the program (`ProgDump.cpp`)

The command 22200 writes the open program as a text file; the lessons and the tests read it. Format (`PETERDUMP 1`):

    PETERDUMP 1
    mode 0|1                      a program is open
    main N                        the index of the main function in the buffer of global objects
    edit MODE BUF ITEM            what is being edited
    BUF IDX DEPTH FUNC PARAM REFBUF REFIDX DATBUF DATIDX CHANGED<TAB>NAME     one line per element
    end

`BUF`: 0 integer constants, 1 classes, 2 global objects, 3 local objects, 4 **the code of the program**, 5 the basic elements. `FUNC` is the number of the
function (`IDF_*` in `resource.h`: for example `IDF_KROK` 20058 is "step"). `REFBUF/REFIDX` says what the element refers to (a use of an object), `DATBUF/DATIDX` its data.
`CHANGED` is for icons: the number of pixels that differ from the empty square (0 = nothing drawn), -1 for other elements. Names are UTF-8.

## Lessons (learning mode)

The app has a list of lessons (the menu of the editor, "Lessons"; the cards of `LessonsActivity` with Start / Continue / Restart). While a lesson is active, a button in the bar of the editor shows or hides the lesson panel. A lesson is a list
of **steps**; a panel next to the editor shows the text of the step and the buttons Check, Hint, Back, Next. The step is done when its conditions hold (checked
on the state dump after every change, and when the learner presses Check) or when the event happens (the program was started, an app was made). Progress is saved.
The lesson texts were **written for this app** (they follow the structure of the help; they do not copy it), in English and Czech; the finished example
programs of the original distribution are not bundled: the lessons build a game from scratch, and the user can open the originals from his own folder.

Lessons are data: `port/android/lessons/*.les`, compiled by `tools/genlessons.py OUT.json [DIR]` into `lessons.json` (an asset of the app, about 80 KB).

    lesson garden                     # the id
    title.en: The garden
    title.cs: Zahrádka
    about.en: ...                     # the list shows this
    about.cs: ...
    step
    en: Text of the step. A name of an element or of a button is a placeholder: {IDF_KROK}, {IDN_START}.   # the editor's own label, quoted, in the language of the text
    en: A second line with the same key is a new paragraph. **bold**
    cs: Česky; the texts of both languages must exist and use the same placeholders (genlessons checks it)
    hint.en: shown by the Hint button
    hint.cs: ...
    check: has main IDF_KROK 4        # every check line must hold (IDF_ names are replaced by the function numbers of resource.h)
    event: run                        # or make; the step is done when the event happens

Conditions (`LessonCheck.java`; Android-free, tested on a host with `android/test/LessonCheckTest.java`):

| Condition | True when |
|---|---|
| `mode` | a program is open |
| `fn NAME` | a function of that name exists (the main function counts) |
| `has SCOPE FUNC [N]` | the code of SCOPE has at least N (1) elements of function FUNC |
| `in SCOPE OUTER INNER [N]` | an element OUTER of SCOPE contains at least N elements INNER (at any depth); INNER is a function number or `@NAME`, a use of the object NAME |
| `uses SCOPE NAME [N]` | the code of SCOPE refers to the object NAME at least N times |
| `obj FUNC\|* NAME` | an object of that name (and function) exists |
| `drawn NAME` | the icon NAME differs from the empty square in 8 pixels or more |
| `size SCOPE N` | the code of SCOPE has at least N elements |

SCOPE is `main`, `fn:NAME` or `all`. Names are compared without case; `~text` = contains; `a|b` = alternatives (the names in the library differ by language, so a check
for a library element writes both: `"~door|~dve"`). Names the learner chooses (Flower, Snake ...) are the same in English and Czech.

How to add a lesson: write it in a `.les` file; run `python3 -I tools/genlessons.py /tmp/lessons.json port/android/lessons` (it prints the number of lessons and steps and refuses
unknown placeholders and missing translations); **replay the steps with `tools/edremote.py`** (below) and check the conditions on the dump with `LessonCheckTest`; the build puts the
file in the app. Experience from the replays (the editor behaves as the Windows one, so the lessons say so): a dropped command goes to the *beginning* of the part it is dropped on (so the digits
of a number are dropped last digit first); the drop target is a point just above the upper right of the dragged picture; a right-drag copies, a left-drag inside a window moves.

## Tests

* **Data layer**: `tools/rtrip.py` loads every program of a folder in the editor, saves it, compares the data byte for byte (apart from the version stamp and the licence number) and plays the original and the saved
  program on the headless runtime. Result on the 171 programs of the Peter 2.50 distribution (test data, not in the repository): all 171 data-identical, all 171 play the same pictures.
* **Scripted screens on Linux**: `PETER_ED_HEADLESS=1 PETER_ED_SCRIPT=script petedit`.
* **`tools/edremote.py EDITOR WORKDIR SCRIPT`** drives the editor through the remote protocol exactly as the app does and takes the pictures of its screen (`shot NAME`,
  `dump NAME` for the state dump; `click`, `dblclick`, `drag`, `rdrag`, `key VK MODS`, `text`, `cmd ID`, `wheel`, `copy SRC DST`, `wait`, `quit`). Pictures and dumps of the user's programs are
  private test output: do not commit them.
* **Lessons**: `genlessons.py` validates all lessons; `LessonCheckTest DUMP "condition" "!condition"` checks conditions against a dump; replay scripts for the garden lesson
  (new program, flower, drawing, parameter drop, copies, loop, body, delete, number constant, digits) were run and the conditions checked.
  The **Dialogs** lesson was replayed whole (number variable, `create button` dropped on it, `text` with a text constant renamed to Exit, `visible` with yes, the condition loop with *is not valid that* and
  *button press or element change*; commands dropped on the empty space of the editing field are added at the end of the function): all its conditions are true on the dump, and the saved program runs in the SDL2 player
  (a gray surface with the button Exit in the middle). The other lessons after the garden lesson were not replayed step by step (their conditions were tried on real programs).
* **Make a program**: the dialog was run through the remote protocol (the editor on x86_64 Android/bionic: a 6 MB APK of a program was made and the message `SHARE` came).
* **Android**: the app builds with the editor and the lessons, `apksigner verify` (v1, v2, v3) succeeds, the libraries of both ABIs and the assets are inside.

## What was and what was not run

Run here: the editor on Linux (headless, SDL2 on a virtual display, remote driver), the x86_64 build of the Android editor, the lesson checks, the whole Android build and the signature check, the export of EXE/ELF/APK files
(the Linux runtime was run; the EXE and the APK were checked by structure and signature), cross builds for Windows (compile and link).

**First run on a real phone** (a screenshot of the lesson Tour on a landscape phone, 0.5.2) found three faults in the Java part that no test here could show, and they are fixed in 0.5.3: (1) the argument of the lines that the editor
writes (`DUMP`, `RUN`, `SHARE`) was cut two characters too early (`EditorLine.arg`, tested on the host by `android/test/EditorLineTest.java`), so *Check* could never read the dump, and *Run* and *Make a program* from the editor
would have failed in the same way; (2) with the panel of a lesson open the editor got only ~520 pixels across and was cut off, so the picture is now made smaller in steps of a half until it has 640 pixels across (480 after
the user zoomed); (3) the buttons of the lesson panel were cut off on a narrow panel, they are in two rows now. The panel also looks at the program by itself after changes in the editor (quietly: it only turns green).
A second report from the phone: the editor stayed English while the lessons were Czech. The editor takes its language from `LC_ALL`/`LANG` (`GetUserDefaultLangID` in the shim); the app now sets `LC_ALL` for the editor process
from the language of the phone (`EditorHost.editorLocale`: Czech, Slovak, German, French, Italian, Polish, Hungarian, Dutch, Danish, Finnish, Norwegian, otherwise English). The Czech editor was run here with `LC_ALL=cs_CZ.UTF-8`
(menus, element names and diacritics are right).

**Not run** (no machine for it): the editor and the runtime as Windows programs; the Android app on a phone or an emulator (so the Java screens, the layout of the lesson panel, the touch handling, and the arm64 and armv7
editor binaries are untested; the x86_64 bionic editor, which is built from the same sources, was run); the sound, music and sprite editors were opened on real data and drew correctly (the music editor with a track of MUSICBOX, its play button was pressed, but the sound was not listened to; the text editor took typed text and shows row and column), but they were not worked through (no notes drawn, no recording); the lessons Garden, Garden with a condition, Marks, Maze, Keyboard, Monsters, Snake and Graphics
are checked structurally and their conditions were tried on real programs, but only First steps (the drops), Garden and Dialogs were replayed step by step.

## Milestones

| | Milestone | State |
|---|---|---|
| E0 | the original editor builds for Windows | links (done); runs on Windows: not tested |
| E1 | data layer on Linux | done: round trips |
| E2 | Win32 shim | done: the user interface files compile unchanged against it |
| E3 | editor on SDL2 / headless / remote | done: scripted clicking through the program editor, the icon editor, dialogs |
| E4 | Android editor | built and signed; needs a test on a phone |
| E5 | Make a program | done: EXE, ELF, APK |
| E6 | Lessons | engine, panel, list, 12 lessons (102 steps) in English and Czech |
| E7 | polish | more lessons (sprites, sounds, music, the plane editor, files), tests on devices |
