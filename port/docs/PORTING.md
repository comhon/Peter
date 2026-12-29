# Porting Peter 2.50: plan, decisions and state

## Goal

* The programs written for Peter 2.50 run unchanged on Linux, Windows and Android (the same program files, the same
  behaviour as the original loader, pixel for pixel in 2D).
* The editor too (a complete game editor), with "export APK": the Windows editor and an Android version of the editor can
  both build an APK of a program.
* **No Win32 library and no emulation of one.**  The original code is rewritten against a small interface of our own
  (`src/rt/Plat.h`).  Plain data structures of file formats (BMP, WAV, the header of an `.exe`) are kept, nothing that
  needs an operating system API.

## Layout

    Peter250src/     the original sources, never modified (reference)
    port/src/rt/     the runtime (port of Peter250src/Loader): buffers, compiler, executor
    port/src/rt/Plat*.{h,cpp}   platform interface and its backends
    port/tools/      import_loader.py (one-shot import), survey.sh / errs.sh (state of the port)

`tools/import_loader.py` copied the Loader sources as UTF-8 with LF line ends; the files are edited by hand from there.

## Decisions

* **Types.**  `PetBase.h` has the integer types of the original (`BYTE`, `WORD`, `DWORD`, `LONG` = 32 bits).  The original
  assumed 32 bit pointers in a few places: `long` became `LONG`, `SIZEOF...DATA` macros that summed field sizes became
  `sizeof(...)`.  Places that cast pointers to `DWORD`/`int` are being found by the compiler (`-m64`).
* **Memory.**  The original allocator (own pages over the system heap, 32 bit addresses) is replaced by `malloc`.
* **Files.**  `CFile` is `FILE*` over `PlatFOpen`, which turns Windows paths (`C:\DIR\FILE.BMP`) into real ones and finds
  files ignoring case.  Programs are read from their `.exe` by the PE section parser in `CBuf::NTHeader/NTSection`.
* **Resources** (palettes, standard icons, cursors) were in the program file; they are built into the runtime
  (`PlatResource`).
* **3D.**  The DirectX 3-8 and OpenGL 1.0/1.1 drivers (`D3DX*`, `D3GL0/1`) are not ported.  The scene description
  (`BufD3D`) stays; one new driver is written for OpenGL (desktop) / OpenGL ES 2+ (Android) with shaders replacing the fixed
  pipeline.
* **Sound.**  The own software mixer of `ExecSnd` is kept; output goes through a platform audio callback.  DirectSound,
  waveOut, MCI (CD), the mixer API and ACM are dropped.
* **Not supported** (functions of the language answer "not supported"): COM ports, DDE, DLL calls, DirectPlay and the
  WSA/UDP layer (a socket layer of the platform interface can come later), printers, the registry (replaced by an INI
  style store), CD audio.
* **Window controls** (buttons, edit boxes, lists, tabs ... that programs can create) were real Win32 controls.  They
  become widgets drawn by the runtime itself on top of the platform window.
* **Text.**  Strings hold bytes of the code page of the language (1250 for Czech ...).  Conversion and case/collation go
  through code page tables generated from the standard code pages (`PlatText`), fonts through a bundled TrueType font and a
  rasteriser instead of GDI.
* **Backends.**  `PlatHeadless` (no window; frames to PPM; used by tests and by the comparison with the Pascal
  interpreter `Petr`), SDL2 for Linux and Windows, a native activity (no Java, `hasCode=false`) for Android, so that
  an APK is only a zip with the runtime library, the manifest and the program, which a program on the phone can build.

## Order of work

1. Data layer: strings, buffers, files, compression, JPEG, program loader (`Load.cpp`).  <- here
2. Compiler of the program to executable items (`Comp*`) and the executor (`Exec*`) without windows, sound and 3D.
3. Headless runner `peterrt` that runs a program for N frames and writes the pictures; compare with the originals.
4. Display, input, timer (SDL2 backend), audio, window controls.
5. 3D driver.
6. Editor (`Prog*`, `Edit*`, `Select`, `Main`), then APK export and the Android editor.

## State of the sources (tools/survey.sh counts compiler errors per file; 0 = compiles with g++ -m64)

Compile (and are in CMakeLists.txt): `Memory`, `File`, `PlatFile`, `PlatText`, `Bitmap`, `Compress`, `JPEG` (stb_image instead of
the IJG library), `Load`, all `Buf*` except `BufD3D`/`BufXFile`, all `Comp*` except `CompNum`, `ExecIco`, `ExecMap`,
`ExecPic`, `ExecSpr`.

Errors left: `CompNum` 56, `BufXFile` 7, `BufD3D` 79, `ExecMus` 54, `ExecTxt` 98, `ExecLog` 99, `ExecSnd` 142, `Main` 145,
`MainFrm` 287, `ExecNum` 369, `ExecCom` 601, `Exec` 834.  These are the files with the windows, files, time, sound and
3D calls; they are what the next rounds are about.

Not ported (the originals stay in `Peter250src/Loader`): DirectX drivers `D3DX4..8`, `D3GL0/1`, `TRIANGLE`, `Stubs.c`, `Trans.c`.
