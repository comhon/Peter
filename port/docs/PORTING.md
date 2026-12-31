# Porting Peter 2.50: plan, decisions and state

## Goal

* The programs written for Peter 2.50 run unchanged on Linux, Windows and Android (the same program files, the same
  behaviour as the original loader, pixel for pixel in 2D).
* The editor too (a complete game editor), with "export APK": the Windows editor and an Android version of the editor can
  both build an APK of a program.
* **No Win32 library and no emulation of one.**  The original code is rewritten against a small interface of our own
  (`src/rt/Plat.h`).  Plain data structures of file formats (BMP, WAV, the header of an `.exe`) are kept, nothing that
  needs an operating system API.
* **As much of Nemecek's code as possible stays as it was**, so that `git diff` and `git blame` still show the original
  author and the original lines (see "Keeping the original code visible").
* 3D has a software renderer, hardware OpenGL (desktop and ES), Direct3D on Windows (the original drivers stay) and, last,
  Vulkan, all behind the one driver interface of the original (`pD3*` function pointers).

## Layout

    Peter250src/     what is left of the original upload (help, installer, tools); the pristine original is on main
    port/src/rt/     the runtime: git mv of Peter250src/Loader, then edited (the port)
    port/src/ed/     the editor: git mv of the sources of Peter250src (commit 3422ccf), then edited (the port of the editor, see EDITOR.md)
    port/src/rt/Plat*.{h,cpp}   platform interface and its backends
    port/src/winshim/ the Windows-API shim for the editor, port/src/export/ the export library (see EDITOR.md)
    port/android/    the Android application (player, library, editor, lessons)
    port/tools/      import_loader.py (one-shot import), survey.sh / errs.sh (state of the port), the tools of the editor (see EDITOR.md)
    port/fonts       Liberation fonts (SIL OFL) for the text rendering
    port/third_party stb_truetype, dr_mp3 (public domain)

## Keeping the original code visible

* The runtime files that come from `Peter250src/Loader` are **Windows-1250 with CRLF line ends**, as the author wrote them.
  `port/.gitattributes` has `* -text`, so git never converts anything.  Edit them with a tool that works on bytes (not an
  editor that re-encodes), and keep the line ends.
* Our own files (`Plat*.cpp`, `SoftGL.cpp`, `GLFixed.*`, `FxGLES.cpp`, `D3DXPort.*`, `Widget.*`, `VMem.cpp`, `PetBase.h`,
  `Plat.h`, `CMakeLists.txt`) are UTF-8 with LF.
* How much of the original stays differs between the two parts (measured on 31 Dec 2026):
  * **Editor:** about 99.4 % of the lines of the 168 original files are unchanged; 32 files changed (+489 / -220 lines).
    Most changes are added lines, and the original code is switched with
    `#ifdef PET_WIN32_ORIGINAL ... #else ... portable ... #endif` (14 editor files use the macro).  The macro is never
    defined, so the original lines stay in place and blame still points at them.
  * **Runtime:** the same macro is used in only 7 files, and the runtime was changed more deeply: 45 of 116 files changed
    (about +2 200 / -11 200 lines), so about 8 % of the original lines no longer exist in the port.  For the rest, blame
    still points at the original author (follow moved and copied lines with the commands below).
* Renames are separate commits that change nothing else (`d980e08` lower-cased the names of the 3D drivers, `a5db885` moved
  the Loader).  To follow lines across such moves and copies:

      git blame -C -C -C port/src/rt/Exec.cpp
      git log --follow -p port/src/rt/Exec.cpp
      git diff main:Peter250src/Loader/Exec.cpp HEAD:port/src/rt/Exec.cpp     # what the port changed in one file

* UTF-8 for future builds is only an idea so far: one isolated re-encode commit (cp1250 to UTF-8, keeping CRLF) listed in
  `.git-blame-ignore-revs`.  Not done; the files keep their bytes.

## Decisions

* **Types.**  `PetBase.h` has the integer types of the original (`BYTE`, `WORD`, `DWORD`, `LONG` = 32 bits).  The original
  assumed 32 bit pointers in a few places: `long` became `LONG` (in the editor this is the one mechanical commit `d1b778a` listed in
  `.git-blame-ignore-revs`), `SIZEOF...DATA` macros that summed field sizes became
  `sizeof(...)`.
* **Memory.**  The original allocator (own pages over the system heap, 32 bit addresses) is replaced by `malloc`;
  `VMem.cpp` has the virtual memory blocks.
* **Files.**  `CFile` is `FILE*` over `PlatFOpen`, which turns Windows paths (`C:\DIR\FILE.BMP`) into real ones and finds
  files ignoring case.  Programs are read from their `.exe` by the PE section parser in `CBuf::NTHeader/NTSection`.
* **Resources** (palettes, standard icons, cursors) were in the program file; they are built into the runtime
  (`PlatRes.cpp`).
* **Sound.**  The own software mixer of `ExecSnd` is kept; output goes through a platform audio callback
  (`PlatAudio.cpp`; MS ADPCM, IMA ADPCM and MP3 decoding in `PlatAudioDecode.cpp`).  DirectSound, waveOut, MCI (CD), the
  mixer API and ACM are dropped.
* **Not supported** (functions of the language answer "not supported"): COM ports, DDE, DLL calls, DirectPlay and the
  WSA/UDP layer (a socket layer of the platform interface can come later), printers, the registry (replaced by an INI
  style store), CD audio.
* **Window controls** (buttons, edit boxes, lists, tabs ... that programs can create) were real Win32 controls.  They are
  widgets drawn by the runtime itself on top of the platform window (`Widget.cpp`).
* **Text.**  Strings hold bytes of the code page of the language (1250 for Czech ...).  Conversion and case/collation go
  through code page tables generated from the standard code pages (`PlatText`, `tools/gen_codepages.py`), fonts through the
  bundled Liberation fonts and `stb_truetype` instead of GDI (`PlatFont.cpp`).
* **Backends.**  `PlatHeadless` (no window; frames to PPM; used by tests and by the comparison with the Pascal
  interpreter `Petr`), SDL2 for Linux and Windows, a native activity (no Java, `hasCode=false`) for Android, so that
  an APK is only a zip with the runtime library, the manifest and the program, which a program on the phone can build.

## Skins of the program windows (Widget.cpp)

The windows that programs create (the start-up and settings windows of a game, dialogs, buttons, lists ...) are drawn by the runtime
itself, so their look is a choice and not a property of the system: **classic** (the Windows look of the original) or **material** (flat, rounded,
tonal colors; with `switches` the check boxes become switches). The choice is made in the settings of the Android application (automatic = Material 3),
per program in the menu of the player (a game can keep its classic windows), by `WidgetSetSkin()` from the host, or with `PETER_SKIN=classic|material|material-dark|material-switches` on the
desktop backends and in the headless runner. A program that sets its own colors keeps them where they are readable (`SkinText`/`SkinBack`).

## 3D

The scene manager (`BufD3D.cpp`) and the drivers of the original keep their structure; a driver fills in the `pD3*` pointers.

| original driver | in the port |
| --- | --- |
| `D3GL0` (OpenGL 1.0, immediate mode), `D3GL1` (OpenGL 1.1, arrays, texture objects) | used as they are; they call `pgl*` functions, which the port binds to one of the back ends below |
| `D3GL2` | a stub in the original, a stub here |
| `D3DX4`..`D3DX8` (DirectX 3, 5, 6, 7, 8) | original code, compiled only on Windows; on other systems `D3DXPort.cpp` has stubs that report "not available" |

The order in which the original tries the interfaces is kept (DX8, DX7, DX6, GL1, GL0, DX5, DX3), so on Linux and Android
GL1 is the first that answers.  The device types of the original map to renderers: HAL / TnLHal = hardware,
MMX / RGB / REF = software.

The back ends behind the `pgl*` functions:

* **Software** (`SoftGL.cpp`, the default): an OpenGL 1.1 of our own on the CPU (matrices, per vertex lighting, clipping,
  perspective correct textures with mip maps, fog, alpha test, stencil, blending, vertex arrays, texture objects).  Slow
  (about 1 microsecond per pixel) but exact and the same on every system.  The picture goes over the 2D screen through
  `PlatOverlay`.
* **Hardware, fixed pipeline** (`PlatGLKind() == 0`): the platform supplies a real OpenGL 1.1+ compatibility context
  (Windows, X11 with Mesa/NVIDIA) and the `pgl*` calls go straight to it, as in the original.
* **Hardware through shaders** (`PlatGLKind() == 1` GLES2, `2` desktop core 3.3): `GLFixed.cpp` is a fixed-function OpenGL
  front end (state tracking, Begin/End, vertex arrays, conversion of all primitives to triangles/lines/points), and
  `FxGLES.cpp` is its back end: generated shaders (lighting, colour material, texture environment, fog, alpha test) per
  state combination.  This is what Android needs and what core-profile systems (macOS, Wayland-only) need.
* **Planned:** a Vulkan back end for the same `FxBackend` interface (the shaders are generated by the same code).

Platform side (`Plat.h`): `PlatGLAvailable/Open/Close/Size/Swap/Proc/Kind`.  The headless backend gets its context from
`PlatGLEgl.cpp` (EGL with a pbuffer, libEGL/libGLESv2/libOpenGL loaded with dlopen; Mesa llvmpipe works without a GPU).

Choose the renderer when running tests:

    PETER_GL=es|core|compat|auto   (unset = software only; es/core go through GLFixed + FxGLES, compat is the pass-through)
    PETER_GLDEBUG=1                shader and GL errors to stderr
    PETER_GLSTATS=1                triangles and pixels of each presented frame (software)

## Tests

* `peterrt PROGRAM.EXE` runs a program without a window.  Environment: `PETER_FRAMES=n` (stop after n frames),
  `PETER_DUMP=prefix` and `PETER_DUMP_EVERY=k` (write PPM pictures), `PETER_INPUT=script` (keys, characters and mouse by
  tick), `PETER_AUDIO_DUMP`, `PETER_REALTIME=1` (the real clock instead of the virtual one), `PETER_TIME=seconds since 1970`
  (the program sees this date and time, so a program that seeds its random numbers from the clock is repeatable).
* Run the same demo with a fixed `PETER_TIME` twice and the pictures are identical; run it with `PETER_GL=es|core|compat` and
  it is the software picture with an average difference below 1 of 255 (the wire frame lines of DESCRIPT differ by the
  line rasterisation rules, the 3D demos of the original distribution all render).
* `androidhost` (see the backends) tests the Android backend on a Linux computer: the picture and its size, the fitting of the view, the
  scaling of the touches, keys, typed text and the soft keyboard request, message boxes, pause and resume, closing.
* The demo programs of the original distribution are test data and are not in this repository.

## Backends and how to build

* **headless** (default, `-DPET_BACKEND=headless`): `peterrt`, no window, virtual clock, scripted input, PPM dumps; used for tests.
* **sdl2** (`-DPET_BACKEND=sdl2`): `peter`, a window with keyboard, mouse, sound and hardware 3D, for Linux and Windows.

      cmake -S port -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DPET_BACKEND=sdl2
      # without the SDL2 development files in the usual places:
      #   -DSDL2_INCLUDE_DIR="<dir>/include/SDL2" -DSDL2_LIBRARY=<path>/libSDL2.so
      cmake --build build
      build/peter program.exe

  `PlatSDL.cpp`: the window (the client area is the display buffer; the user can resize it, the runtime scales its picture as it did
  in Windows), the keys (SDL to Windows virtual keys, typed text to the code page of the program), the mouse, the timer, message boxes.
  `PlatAudioSDL.cpp`: the queue of mixed buffers played by the audio thread.  `PlatGLSDL.cpp`: a context on a hidden window,
  rendering into a frame buffer object, read back and shown as the 3D picture of the display (`PlatOverlay`); `PETER_GL=compat|core|es`
  chooses the kind (default compatibility, then core, then ES), `PETER_GL=off` switches the hardware off.
  Tests on a virtual display: `Xvfb :99 &`, `DISPLAY=:99 SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE=out.raw build/peter prog.exe`,
  `PETER_SDLDUMP=file.ppm` writes the shown picture, `PETER_SDLDEBUG=1` traces the events.
* SDL makes its own OpenGL context for the window surface unless `SDL_HINT_FRAMEBUFFER_ACCELERATION` is 0; the backend sets it,
  otherwise the context of the 3D renderer is taken away behind the back of the runtime.

* **android** (`-DPET_BACKEND=android`): `libpeter.so` for the application in `port/android/` (see below).  `PlatAndroid.cpp` is the
  platform layer: the runtime runs on a thread of its own (16 MB stack), the Java side posts touches, keys and typed text into a queue
  that `PlatPump` drains on the runtime thread; the display goes to an `ANativeWindow` (the buffer has the size of the client area of
  the program and the system scales it).  A touch is the left button of the mouse (double tap = double click; the right button
  comes from the menu of the player or a tap with two fingers); the soft keyboard is shown while a control that takes a text has the
  focus (`WidgetWantsText`).  A press lasts at least one timer tick (a program that looks at the buttons once per tick would miss a very
  quick tap).  `PlatAudioAndroid.cpp`: OpenSL ES, a buffer queue of 4 x 20 ms.  `PlatGLEgl.cpp`: hardware 3D through an EGL pbuffer
  and GLES 2, read back into the overlay of the display (`PETER_GL=es|soft`, chosen in the settings of the application).
* **android-host** (`-DPET_BACKEND=android-host`): the same `PlatAndroid.cpp` on a Linux computer, with a fake JNI environment and a fake
  `ANativeWindow` (`tools/androidhost/harness.cpp`) so that the backend can be tested without a phone.  The headers of the NDK
  (`jni.h`, `android/*.h`) are not in the repository (`-DPET_ANDROID_HEADERS=<dir>` with `hostcompat.h` that fakes the rest).  A script
  plays the part of the Java side: `window w h`, `touch action x y button`, `key code down|up`, `vkey`, `text`, `pause`/`resume`, `close`,
  `dump file.ppm`, `resize w h` (rotation), `fit on|off`, `aim dx dy`, `mbtn b down|up`, `expect finished|view|size|messages|keyboard|frames|3d`, `answer n`, `stat`.

The Android application (`port/android/`, package `io.github.comhon.peter`, minSdk 21): no AndroidX and no downloads from Maven; the Material 3
look (tonal colors, dynamic color on Android 12+, dialogs, bottom sheets, list items, buttons, search field) is made from the widgets of
the platform in `Ui.java`.  `MainActivity` is the library of programs (import an exe, a zip or a folder; thumbnails of the last picture of
each program), `SettingsActivity` (theme, dynamic color, 3D on the GPU or software, orientation, on-screen keys, haptics, screen on),
`PlayerActivity` runs in a process of its own (`:player`; the runtime keeps its state in global variables, so the process ends with the program).
A crash of the native code or of Java writes `crash.txt`, and the library offers to share it at the next start.  Build:

      ANDROID_HOME=<sdk> ANDROID_NDK=<ndk> PETER_KEYSTORE=... PETER_KEYSTORE_PASS=... PETER_KEY_ALIAS=... sh port/android/build.sh

(`aapt2`, `javac`, `d8`, `zipalign`, `apksigner` of the build tools; the key is never in the repository, without one a test key is made.)
Programs of the user are never part of the application.

The display: the picture of the program is a `TextureView` (a SurfaceView is a layer of its own that the system places and scales, and on some
phones it stayed in the old place after a rotation).  The runtime writes the client area of the program to the buffer (`ANativeWindow_lock`) and the
view stretches it to its own size; `FitLayout` gives the view the shape of the client area.  The activity tells the runtime two sizes: the *area*
(the whole window) and the *view* (the picture fitted into the area; the touches are scaled by it).  A window that the program maximizes (or
puts to the full screen) is either *fitted* (the default: the client area keeps the size the program asked for, the picture is scaled to the
screen) or *filled* (the client area is the size of the screen, its long side capped at 1600 pixels): the menu has a button for it and the choice
is remembered for each program; a program that draws 3D graphics gets the fill by itself the first time.
The sound: the mixer of the runtime (`SoundWriteBuf` in `ExecSnd.cpp`) interpolates the samples (the original takes the nearest one, which
crackles when a sound is played at another rate than the mixer has; the original code is kept under `PET_WIN32_ORIGINAL`).
The music (`PlatMusic*`) is the `MediaPlayer` of Android (MIDI, MP3, WAV, OGG, ...): the runtime writes the data into a file and `Music.java` plays it.
Controls: the touch screen is the mouse (a tap clicks); the pad (arrows, Esc, Enter, Ctrl, Space); and `Controls3D.java`, the controls of a 3D game
that start by themselves when a program draws 3D graphics for the first time.  A floating stick walks (the Up and Down keys); its sideways push turns by
moving the pointer (the same axis as the arrows, but analog); a drag moves the pointer like a trackpad without a click, so the camera of a game that
follows the mouse turns.  Three buttons: Fire (the left button of the mouse; a finger that moves away from it aims, so shooting does not block the look),
Run (held: Shift is held while the stick is pushed, and the turning is slower) and Esc (the menu of the game).  The controls are shown only over a
3D picture: the runtime tells the player when a 3D picture appears and when it is gone (`Bridge.mode3d(on, menu)`, from `PlatAndroid.cpp`, where `menu`
means that controls of the program are over the picture; the software renderer clears the overlay when it is freed), so the windows before and after
a game, and a menu that the program shows instead of the picture, have the plain touch screen.  When the program has controls over a live 3D picture, the
controls fade and the touches in the 4:3 area in the middle go to the program as clicks.  The gamepad icon of the menu cycles the three modes
and remembers it for the program (the mode that the 3D picture turned on by itself is given back when the picture is gone).

Pointer sizes: the runtime was written for 32 bits.  The places where a pointer was stored in a `DWORD` are cast through `size_t` (clang
refuses `(DWORD)pointer` in C++), the memory blocks of `D3DMemory` use the virtual addresses of `VMem` (a real pointer does not fit into
a number of the program).  `-fsigned-char` for the runtime: `char` is unsigned on ARM.

The window icon is the original one of Peter (`src/ed/Res/Peter4.ico`, rabbit Petrik), made into `PlatIcon.inc` by `tools/mkicon.py`.
(`peter.png` in the root of the repository is a screenshot of the editor, not an icon; it is the reference for the look of the editor.)

## Order of work

1. Data layer: strings, buffers, files, compression, JPEG, program loader (`Load.cpp`).  *done*
2. Compiler of the program to executable items (`Comp*`) and the executor (`Exec*`).  *done*
3. Headless runner `peterrt`; all demo programs of the distribution run.  *done*
4. Text, controls (widgets), sound mixer, 3D (software + hardware OpenGL/ES).  *done in the headless backend*
5. Backends with a window: SDL2 (Linux, Windows) with audio and hardware 3D *done on Linux*; the Android application *done and in testing on a phone* (display, touch, sound, music, 3D controls); the first compile and run on Windows.
6. Original DirectX drivers compiled on Windows; Vulkan back end.
7. Editor (`Prog*`, `Edit*`, `Select`, `Main`) on a shim of the Windows API, "Make a program" (EXE, ELF, APK), the Android editor and the lessons *done, see EDITOR.md*; what was not run on real devices is listed there.
8. Later: a clean `universal` branch without the Windows-styled names, Vulkan, UTF-8 sources, more lessons.

## Not ported yet

Console mode rendering, MIDI on the desktop backends (`PlatMusic*` are stubs there; on Android they use the system player), cursors from icons,
Vulkan.  The editor is ported (see EDITOR.md); not tested on real Windows and Android devices.  `Peter.dsp` and `Resource.rc` of the
original are kept for reference.
