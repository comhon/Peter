// The interface between the runtime and the system it runs on (window, input, sound, time, files).  Backends:
// PlatHeadless.cpp (no window, for tests), later SDL2 (Linux, Windows) and the native activity of Android.
#ifndef PLAT_H
#define PLAT_H

// milliseconds from an arbitrary start (monotonic)
DWORD PlatTicks();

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

#endif
