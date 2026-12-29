// The interface between the runtime and the system it runs on (window, input, sound, time, files).  Backends:
// PlatHeadless.cpp (no window, for tests), later SDL2 (Linux, Windows) and the native activity of Android.
#ifndef PLAT_H
#define PLAT_H

// milliseconds from an arbitrary start (monotonic)
DWORD PlatTicks();

// the clock in nanoseconds; tests use a virtual clock that moves only when the program waits or asks for the time
__int64 PlatClockNs();
void PlatClockVirtual(BOOL virt);
BOOL PlatClockIsVirtual();
void PlatClockAdvanceTo(__int64 ns);					// virtual clock only

// a message the user has to read (before the program ends)
void PlatMessage(const char* title, const char* text);


// --- files: the names are those of the program (Windows style paths with \ or /, in any case; the backend finds the
// real file, ignoring the case on systems where it matters) ---
void* PlatFOpen(const char* name, const char* mode);	// FILE*, NULL = error
int PlatFileAttr(const char* name);						// FILE_ATTRIBUTE_*, -1 = does not exist
BOOL PlatFileSetAttr(const char* name, int attr);
BOOL PlatFileDelete(const char* name);
BOOL PlatFileTime(const char* name, FILETIME* time, int which);	// 0 creation, 1 last read, 2 last write
BOOL PlatFileSetTime(const char* name, const FILETIME* time);
BOOL PlatFileSetTimes(const char* name, const FILETIME* create, const FILETIME* access, const FILETIME* write);	// NULL = unchanged (the creation time cannot be set on Unix)
BOOL PlatFileSetSize(void* file, int size);				// of an open file (FILE*)

// --- built-in data of the runtime (palettes, standard icons ...) ---
BOOL PlatResource(int id, const char* type, const BYTE** data, int* size);

// --- icons and mouse cursors made from the icons of the program (opaque handles, NULL = none) ---
void PlatDestroyIcon(void* icon);
void PlatDestroyCursor(void* cursor);

// --- sound of a program (a buffer the platform made from a sound, opaque; NULL = none) ---
void PlatSoundFree(void* buffer);

// --- text: code page <-> UTF-16, case, collation (PlatText.cpp); a page is a Windows code page number ---
int PlatMultiToWide(int page, const char* src, int srcLen, WCHAR* dst, int dstLen);
int PlatWideToMulti(int page, const WCHAR* src, int srcLen, char* dst, int dstLen);
void PlatUpper(int page, char* txt);
void PlatLower(int page, char* txt);
int PlatCompare(int page, const char* a, int na, const char* b, int nb);		// 1 less, 2 equal, 3 greater

// --- misc ---
int PlatString(int id, char* buf, int size);			// a text built into the runtime (STRINGTABLE of the original), length
void PlatTempName(char* buf, int size);					// a name of a new temporary file
int PlatGetCwd(char* buf, int size);					// the current directory, length

// --- sound decoding: a compressed sound (the WAVEFORMATEX header of SizeHead bytes + data) to PCM in a new buffer made with
// MemGet; FALSE = the format is not supported (PlatAudio.cpp) ---
BOOL PlatAudioDecode(int format, const BYTE* data, int size, int sizeHead, BYTE** out, int* outSize, int* rate, int* channels, int* bits);
int PlatFileSize(void* file);							// the size of an open file (FILE*), -1 = error


// --- music (MIDI): the original played it through the Windows sequencer; times are in milliseconds ---
BOOL PlatMusicOpen(const void* data, int size, int* length);	// opens the music, stopped at the start
void PlatMusicClose();
BOOL PlatMusicPlay();									// plays (continues) from the current position, FALSE = error
void PlatMusicPause();
void PlatMusicSeek(int pos);
int PlatMusicPos();
BOOL PlatMusicEnded();									// TRUE once after the music has played to its end


// --- directories and file operations (names as in the files section above) ---
BOOL PlatCreateDir(const char* name);
BOOL PlatRemoveDir(const char* name);
BOOL PlatMoveFile(const char* from, const char* to);
BOOL PlatCopyFile(const char* from, const char* to, BOOL failIfExists);
BOOL PlatSetCurrentDir(const char* name);
int PlatFullPath(const char* name, char* buf, int size);	// complete name of a file, 0 = error
int PlatSystemDir(char* buf, int size);					// the "Windows" folder of programs: the data folder of the runtime
int PlatDataDir(char* buf, int size);					// folder for the data of the runtime (INI files, registry)
BOOL PlatDiskFree(DWORD* sectorsPerCluster, DWORD* bytesPerSector, DWORD* freeClusters, DWORD* totalClusters);
int PlatDriveType(const char* root);					// DRIVE_* (the whole file system is one drive)
int PlatLogicalDrives();								// bit mask of drives (bit 2 = C: is the file system)
int PlatVolumeLabel(char* buf, int size);

// find files by a mask with wildcards * and ? (also in the folders of the mask)
struct PlatFindData
{
	char	name[260];
	int		attr;
	DWORD	sizeHigh;
	DWORD	sizeLow;
	FILETIME creation;
	FILETIME access;
	FILETIME write;
};
void* PlatFindFirst(const char* mask, PlatFindData* data);	// NULL = nothing found
BOOL PlatFindNext(void* find, PlatFindData* data);
void PlatFindClose(void* find);

// --- INI files (GetPrivateProfileString and WritePrivateProfileString) and the registry (emulated in a file of the data folder) ---
int PlatIniGet(const char* file, const char* section, const char* key, const char* def, char* buf, int size);
BOOL PlatIniSet(const char* file, const char* section, const char* key, const char* value);	// key NULL = delete the section, value NULL = delete the key
BOOL PlatRegGet(DWORD root, const char* subkey, const char* name, int* type, void* buf, int* size);	// type REG_SZ / REG_DWORD
BOOL PlatRegSet(DWORD root, const char* subkey, const char* name, int type, const void* data, int size);
BOOL PlatRegDel(DWORD root, const char* subkey, const char* name);

// --- time ---
void PlatLocalTime(SYSTEMTIME* time);
BOOL PlatSetLocalTime(const SYSTEMTIME* time);			// FALSE = not allowed
BOOL PlatSystemTimeToFileTime(const SYSTEMTIME* st, FILETIME* ft);
BOOL PlatFileTimeToSystemTime(const FILETIME* ft, SYSTEMTIME* st);
BOOL PlatFileTimeToLocal(const FILETIME* in, FILETIME* out);
BOOL PlatLocalFileTimeToFile(const FILETIME* in, FILETIME* out);
__int64 PlatCounter();									// high resolution counter
__int64 PlatCounterFreq();

// --- the dialog to select a file (on screen); FALSE = cancelled or not available ---
BOOL PlatFileDialog(BOOL save, const char* title, const char* filter, const char* initialDir, char* name, int size);

// the dialog to enter a text (a program asks for it): the result is in 'result', FALSE = cancelled
BOOL PlatTextDialog(const char* title, const char* text1, const char* text2, const char* text3, const char* cancel, char* result, int size);

// list of the fonts the platform offers, one name per line (CR LF)
class CString;
void PlatEnumFonts(CString& list);

// message box asked by a program: flags as MB_* (low 4 bits the buttons), result as ID* (1 OK, 2 Cancel, 3 Abort, 4 Retry, 5 Ignore, 6 Yes, 7 No)
int PlatMessageBox(const char* text, const char* title, int flags);

// --- other programs: not supported on all systems ---
BOOL PlatRunProgram(const char* commandLine, BOOL wait, int* exitCode);

// --- system information ---
int PlatLanguage();										// primary Windows language ID (9 = English, 5 = Czech ...)
const char* PlatCommandLine();
const char* PlatProgramFile();							// complete name of the program file
void PlatSetProgram(const char* exe, const char* commandLine);
void PlatSetDataDir(const char* dir);


// --- PCM sound output: the runtime mixes the sound itself and gives the platform the finished buffers (copied), which play
// in the order they came; the device plays silence when the queue is empty ---
BOOL PlatAudioOpen(int rate, int channels, int bits);
void PlatAudioClose();
void PlatAudioReset();									// drops the queued data, the position goes to 0
BOOL PlatAudioWrite(const void* data, int size);		// queues a buffer; FALSE = error
int PlatAudioPending();									// number of the queued buffers not yet played
void PlatAudioPause(BOOL pause);
DWORD PlatAudioPosition();								// samples played since the open or the reset


// --- events and the timer of the program ---
#define PLAT_TICK	1			// the timer ticked
#define PLAT_QUIT	2			// the window was closed
void PlatSetTimer(int ms);				// the timer of the program: a tick every ms milliseconds
void PlatKillTimer();
BOOL PlatTickPending();					// a tick came and has not been taken by PlatPump
int PlatPump(BOOL wait);				// handles the events of the window (the input events call the On... functions of the runtime);
										// wait = until the next tick; returns PLAT_* flags of what happened
void PlatCloseWindow();
void PlatMousePos(int* x, int* y);		// the mouse in the client area of the window


// --- the window and its display (the client area, 32-bit pixels) ---
BOOL PlatWindowMaximized();
void PlatClientSize(int* width, int* height);			// the size of the client area of the window
// draws a rectangle of a bitmap into the client area.  The bitmap is in the layout of a DIB: the rows go from the bottom up,
// 'data' points to the first row (the lowest one) of the rectangle, 'srcLeft' is the offset of its left edge in the row,
// 'stride' is the length of a row in bytes; 8 bits per pixel use 'palette' (256 entries B,G,R,0), 32 bits are B,G,R,0.
void PlatBlit(int left, int top, int width, int height, const BYTE* data, int srcLeft, int stride, int bpp, const BYTE* palette);
void PlatFillRect(int left, int top, int width, int height, DWORD rgb);	// 0x00RRGGBB
void PlatPresent();										// makes what was drawn visible
const DWORD* PlatScreen(int* width, int* height);		// the pixels drawn so far (0x00RRGGBB), for tests and screenshots
void PlatSetCaption(const char* text);

void PlatScreenInfo(int* width, int* height, int* fullWidth, int* fullHeight, int* bits);	// usable area, whole display, bits per pixel
int PlatCodePage();										// the Windows code page of the system (1250, 1252 ...)
void PlatExit(int code);								// ends the program

BOOL PlatCreateWindow(const char* title, int clientWidth, int clientHeight);	// the window of the program (not shown yet)
BOOL PlatSetFullScreen(BOOL full, int* width, int* height);	// the window over the whole display; gives the size of the display
int PlatVideoModes(int* width, int* height, int* bits, int max);	// the sizes the display offers (the desktop at least)
void PlatWindowRect(int* left, int* top, int* width, int* height);	// the window with its frame on the display
BOOL PlatKeyState(int vk);								// the key is down now (VK_SHIFT, VK_CONTROL, VK_MENU ...)
BOOL PlatToggleState(int vk);							// the toggle key is on (VK_NUMLOCK, VK_CAPITAL, VK_SCROLL, VK_INSERT)

// mouse events of the window (what)
#define PLAT_MOUSE_MOVE		0
#define PLAT_MOUSE_LDOWN	1
#define PLAT_MOUSE_LDBL		2
#define PLAT_MOUSE_LUP		3
#define PLAT_MOUSE_RDOWN	4
#define PLAT_MOUSE_RDBL		5
#define PLAT_MOUSE_RUP		6

// the state of the window of the program
#define PLAT_WIN_HIDE		0
#define PLAT_WIN_SHOW		1
#define PLAT_WIN_MAXIMIZE	2
#define PLAT_WIN_MINIMIZE	3
#define PLAT_WIN_RESTORE	4
void PlatShowWindow(int state);
void PlatSetClientSize(int width, int height);			// resizes the window (the centre stays)
void PlatSetTopmost(BOOL top);
void PlatSetForeground(BOOL front);						// the program becomes (front) / stops being the active one
void PlatSetCursor(void* cursor);						// the mouse cursor made from an icon of the program (NULL = the arrow)
void PlatSetMousePos(int x, int y);						// moves the mouse (in the client area)
void PlatScreenCapture(int x, int y, int width, int height, BYTE* rgb);	// 24 bits B,G,R from the screen, rows from the bottom; FALSE data when not possible

// draws a line of text into a 1-bit mask (DIB layout, rows from the bottom up, 0 = the text, width rounded to 16 bits):
// font style flags PLAT_FONT_*, height in pixels (0 = default), relative width, angle in radians
#define PLAT_FONT_BOLD		1
#define PLAT_FONT_ITALIC	2
#define PLAT_FONT_UNDERLINE	4
#define PLAT_FONT_STRIKEOUT	8
#define PLAT_FONT_SERIF		16
#define PLAT_FONT_MONO		32
void PlatTextMask(const char* text, int x, int y, int height, double width, double angle, int flags, BYTE* mask, int maskWidth, int maskHeight);
int PlatTextWidth(const char* text, int height, double width, int flags);

// --- the output of the 3D rendering ---
// The renderer of the original program lives in its own child window above the screen.  The software renderer hands the picture to the
// platform here: the pixels (the low 24 bits 0xRRGGBB, rows from the top) are shown over the drawn screen (and under the controls).
// NULL pixels (or an empty size) remove the picture.
void PlatOverlay(int left, int top, int width, int height, const DWORD* pixels);

// the OpenGL of the platform, for the hardware rendering (the functions are the ones of OpenGL 1.0/1.1 or the equivalents of them)
BOOL PlatGLAvailable();
int PlatGLKind();										// 0 = OpenGL with the fixed pipeline, 1 = OpenGL ES 2+ (shaders only), 2 = desktop core profile (shaders only)
BOOL PlatGLOpen(int left, int top, int width, int height, int colorBits, int stencilBits);	// makes the rendering surface (the area of the window) and the context current
void PlatGLClose();
void PlatGLSize(int left, int top, int width, int height);
void PlatGLSwap();										// shows what was rendered
void* PlatGLProc(const char* name);						// the address of a function of OpenGL

#endif
