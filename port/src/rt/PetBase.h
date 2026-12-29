// Basic types of the runtime.  Nothing here calls an operating system: these are the plain integer types the original
// source was written with (BYTE, WORD, DWORD ...) and the file format structures of the BMP and WAV files.
#ifndef PETBASE_H
#define PETBASE_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <new>

typedef uint8_t			BYTE;
typedef uint16_t		WORD;
typedef uint32_t		DWORD;
typedef uint64_t		QWORD;
typedef uint64_t		ULONGLONG;
typedef int64_t			LONGLONG;
typedef int32_t			LONG;
typedef uint32_t		ULONG;
typedef uint32_t		UINT;
typedef int				BOOL;
typedef char			TCHAR;
typedef char*			LPSTR;
typedef const char*		LPCSTR;
typedef char*			LPTSTR;
typedef const char*		LPCTSTR;
typedef void*			LPVOID;
typedef BYTE*			LPBYTE;
typedef int				INT;

#ifndef TRUE
#define TRUE			1
#define FALSE			0
#endif
#define MAXDWORD		0xffffffff
#define _T(x)			x
#define __int64			long long

#define LOWORD(l)		((WORD)((DWORD)(l) & 0xffff))
#define HIWORD(l)		((WORD)(((DWORD)(l) >> 16) & 0xffff))
#define LOBYTE(w)		((BYTE)((DWORD)(w) & 0xff))
#define HIBYTE(w)		((BYTE)(((DWORD)(w) >> 8) & 0xff))
#define MAKELONG(a, b)	((LONG)(((WORD)((DWORD)(a) & 0xffff)) | ((DWORD)((WORD)((DWORD)(b) & 0xffff))) << 16))
#define RGB(r, g, b)	((DWORD)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#define GetRValue(rgb)	((BYTE)(rgb))
#define GetGValue(rgb)	((BYTE)(((WORD)(rgb)) >> 8))
#define GetBValue(rgb)	((BYTE)((rgb) >> 16))

// the old compiler's calling convention keywords mean nothing here
#define _fastcall
#define __fastcall
#define WINAPI
#define CALLBACK

// --- file format structures (the layout is the file format; they have to stay packed) ---
#pragma pack(push, 1)
struct RGBQUAD { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; };
struct BITMAPFILEHEADER { WORD bfType; DWORD bfSize; WORD bfReserved1, bfReserved2; DWORD bfOffBits; };
struct BITMAPINFOHEADER
{
	DWORD biSize; LONG biWidth, biHeight; WORD biPlanes, biBitCount; DWORD biCompression, biSizeImage;
	LONG biXPelsPerMeter, biYPelsPerMeter; DWORD biClrUsed, biClrImportant;
};
struct BITMAPINFO { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; };
struct PALETTEENTRY { BYTE peRed, peGreen, peBlue, peFlags; };
struct WAVEFORMATEX { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign, wBitsPerSample, cbSize; };
#pragma pack(pop)
#define BI_RGB			0
#define BI_RLE8			1
#define WAVE_FORMAT_PCM	1

struct FILETIME { DWORD dwLowDateTime, dwHighDateTime; };
struct SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; };

// --- the header of a Windows program file (.exe): the programs made by Peter keep their data in a section of it ---
#pragma pack(push, 1)
struct IMAGE_DOS_HEADER
{
	WORD e_magic, e_cblp, e_cp, e_crlc, e_cparhdr, e_minalloc, e_maxalloc, e_ss, e_sp, e_csum, e_ip, e_cs, e_lfarlc, e_ovno;
	WORD e_res[4]; WORD e_oemid, e_oeminfo; WORD e_res2[10]; LONG e_lfanew;
};
struct IMAGE_FILE_HEADER
{
	WORD Machine, NumberOfSections; DWORD TimeDateStamp, PointerToSymbolTable, NumberOfSymbols; WORD SizeOfOptionalHeader, Characteristics;
};
struct IMAGE_DATA_DIRECTORY { DWORD VirtualAddress, Size; };
struct IMAGE_OPTIONAL_HEADER32
{
	WORD Magic; BYTE MajorLinkerVersion, MinorLinkerVersion; DWORD SizeOfCode, SizeOfInitializedData, SizeOfUninitializedData,
		AddressOfEntryPoint, BaseOfCode, BaseOfData, ImageBase, SectionAlignment, FileAlignment;
	WORD MajorOperatingSystemVersion, MinorOperatingSystemVersion, MajorImageVersion, MinorImageVersion, MajorSubsystemVersion,
		MinorSubsystemVersion; DWORD Win32VersionValue, SizeOfImage, SizeOfHeaders, CheckSum; WORD Subsystem, DllCharacteristics;
	DWORD SizeOfStackReserve, SizeOfStackCommit, SizeOfHeapReserve, SizeOfHeapCommit, LoaderFlags, NumberOfRvaAndSizes;
	IMAGE_DATA_DIRECTORY DataDirectory[16];
};
struct IMAGE_NT_HEADERS { DWORD Signature; IMAGE_FILE_HEADER FileHeader; IMAGE_OPTIONAL_HEADER32 OptionalHeader; };
struct IMAGE_SECTION_HEADER
{
	BYTE Name[8]; DWORD VirtualSize, VirtualAddress, SizeOfRawData, PointerToRawData, PointerToRelocations, PointerToLinenumbers;
	WORD NumberOfRelocations, NumberOfLinenumbers; DWORD Characteristics;
};
#pragma pack(pop)
#define IMAGE_DOS_SIGNATURE			0x5A4D
#define IMAGE_NT_SIGNATURE			0x00004550
#define IMAGE_SIZEOF_SECTION_HEADER	40

struct RECT { LONG left, top, right, bottom; };
struct POINT { LONG x, y; };
struct SIZE { LONG cx, cy; };


#define DOUBLE_INFINITY_VALUE	((ULONGLONG)0x7ff0000000000000ULL)

// --- vector, matrix and color of the 3D part (plain structures, the same as in the DirectX of the original) ---
struct D3DVECTOR { float x, y, z; };
struct D3DXVECTOR3 { float x, y, z; };
struct D3DXVECTOR4 { float x, y, z, w; };
struct D3DMATRIX
{
	float _11, _12, _13, _14;
	float _21, _22, _23, _24;
	float _31, _32, _33, _34;
	float _41, _42, _43, _44;
};
struct D3DCOLORVALUE { float r, g, b, a; };

#define MAKEFOURCC(c0, c1, c2, c3) \
	((DWORD)(BYTE)(c0) | ((DWORD)(BYTE)(c1) << 8) | ((DWORD)(BYTE)(c2) << 16) | ((DWORD)(BYTE)(c3) << 24))

typedef char16_t		WCHAR;
typedef const char16_t*	LPCWSTR;
typedef char16_t*		LPWSTR;
int lstrlenW(const WCHAR* s);
inline int lstrlen(const char* s) { return (int)strlen(s); }

// --- placeholders of the DirectDraw/Direct3D structures that only describe pixel formats and devices of the original;
// the port keeps the names where the code of the 3D part still mentions them, the OpenGL driver does not fill them ---
struct GUID { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; };
struct DDPIXELFORMAT
{
	DWORD dwSize, dwFlags, dwFourCC, dwRGBBitCount, dwRBitMask, dwGBitMask, dwBBitMask, dwRGBAlphaBitMask;
};
enum D3DLIGHTTYPE { D3DLIGHT_POINT = 1, D3DLIGHT_SPOT = 2, D3DLIGHT_DIRECTIONAL = 3, D3DLIGHT_FORCE_DWORD = 0x7fffffff };

typedef long long		hyper;
typedef int				D3DRENDERSTATETYPE;

#define BI_RLE4			2

// the main header of an AVI file (the RIFF "avih" chunk, with its fourcc and size)
struct AVIMAINHEADER
{
	DWORD fcc, cb, dwMicroSecPerFrame, dwMaxBytesPerSec, dwPaddingGranularity, dwFlags, dwTotalFrames, dwInitialFrames,
		dwStreams, dwSuggestedBufferSize, dwWidth, dwHeight, dwReserved[4];
};

// --- the formats of the compressed sounds a program may keep (as the WAV / MP3 files had them) ---
#define WAVE_FORMAT_ADPCM		2
#define WAVE_FORMAT_IMA_ADPCM	0x11
#define WAVE_FORMAT_MPEG		0x50
#define WAVE_FORMAT_MPEGLAYER3	0x55
#define ACM_MPEG_LAYER1			1
#define ACM_MPEG_LAYER2			2
#define ACM_MPEG_LAYER3			4
#define ACM_MPEG_STEREO			1
#define ACM_MPEG_JOINTSTEREO	2
#define ACM_MPEG_DUALCHANNEL	4
#define ACM_MPEG_SINGLECHANNEL	8
#define ACM_MPEG_PRIVATEBIT		1
#define ACM_MPEG_COPYRIGHT		2
#define ACM_MPEG_ORIGINALHOME	4
#define ACM_MPEG_PROTECTIONBIT	8
#define ACM_MPEG_ID_MPEG1		0x10
#define MPEGLAYER3_WFX_EXTRA_BYTES	12
#define MPEGLAYER3_ID_MPEG			1
#define MPEGLAYER3_FLAG_PADDING_OFF	2

#pragma pack(push, 1)
struct MPEGLAYER3WAVEFORMAT
{
	WAVEFORMATEX wfx; WORD wID; DWORD fdwFlags; WORD nBlockSize, nFramesPerBlock, nCodecDelay;
};
struct MPEG1WAVEFORMAT
{
	WAVEFORMATEX wfx; WORD fwHeadLayer; DWORD dwHeadBitrate; WORD fwHeadMode, fwHeadModeExt, wHeadEmphasis, fwHeadFlags;
	DWORD dwPTSLow, dwPTSHigh;
};
#pragma pack(pop)

#endif
