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
#define APIENTRY
#define WINGDIAPI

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
	BYTE Name[8]; union { DWORD PhysicalAddress; DWORD VirtualSize; } Misc; DWORD VirtualAddress, SizeOfRawData, PointerToRawData, PointerToRelocations, PointerToLinenumbers;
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
	union
	{
		struct
		{
			float _11, _12, _13, _14;
			float _21, _22, _23, _24;
			float _31, _32, _33, _34;
			float _41, _42, _43, _44;
		};
		float m[4][4];
	};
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
	DWORD dwZBufferBitDepth;	// (in ddraw.h the same place as dwRGBBitCount; the port keeps them apart, nothing reads them here)
};
enum D3DLIGHTTYPE { D3DLIGHT_POINT = 1, D3DLIGHT_SPOT = 2, D3DLIGHT_DIRECTIONAL = 3, D3DLIGHT_FORCE_DWORD = 0x7fffffff };

struct D3DMATERIAL8 { D3DCOLORVALUE Diffuse, Ambient, Specular, Emissive; float Power; };
struct D3DLIGHT8
{
	D3DLIGHTTYPE Type;
	D3DCOLORVALUE Diffuse, Specular, Ambient;
	D3DVECTOR Position, Direction;
	float Range, Falloff, Attenuation0, Attenuation1, Attenuation2, Theta, Phi;
};
typedef DWORD D3DCOLOR;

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


// Key codes. The numbers are the Windows virtual-key codes: programs store keys by these numbers, so the port keeps them
// and the platform layer translates its own key events to them.
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_CANCEL 0x03
#define VK_MBUTTON 0x04
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_CLEAR 0x0C
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_CAPITAL 0x14
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_SELECT 0x29
#define VK_PRINT 0x2A
#define VK_EXECUTE 0x2B
#define VK_SNAPSHOT 0x2C
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_HELP 0x2F
#define VK_LWIN 0x5B
#define VK_RWIN 0x5C
#define VK_APPS 0x5D
#define VK_NUMPAD0 0x60
#define VK_NUMPAD1 0x61
#define VK_NUMPAD2 0x62
#define VK_NUMPAD3 0x63
#define VK_NUMPAD4 0x64
#define VK_NUMPAD5 0x65
#define VK_NUMPAD6 0x66
#define VK_NUMPAD7 0x67
#define VK_NUMPAD8 0x68
#define VK_NUMPAD9 0x69
#define VK_MULTIPLY 0x6A
#define VK_ADD 0x6B
#define VK_SEPARATOR 0x6C
#define VK_SUBTRACT 0x6D
#define VK_DECIMAL 0x6E
#define VK_DIVIDE 0x6F
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define VK_F12 0x7B
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91
#define VK_LSHIFT 0xA0
#define VK_RSHIFT 0xA1
#define VK_LCONTROL 0xA2
#define VK_RCONTROL 0xA3
#define VK_LMENU 0xA4
#define VK_RMENU 0xA5


#define REG_SZ 1
#define REG_DWORD 4
#define DRIVE_FIXED 3


// character sets of fonts (the numbers are stored in the fonts of the programs)
typedef DWORD COLORREF;
#define ANSI_CHARSET 0
#define DEFAULT_CHARSET 1
#define SYMBOL_CHARSET 2
#define SHIFTJIS_CHARSET 128
#define HANGEUL_CHARSET 129
#define GB2312_CHARSET 134
#define CHINESEBIG5_CHARSET 136
#define GREEK_CHARSET 161
#define TURKISH_CHARSET 162
#define VIETNAMESE_CHARSET 163
#define HEBREW_CHARSET 177
#define ARABIC_CHARSET 178
#define BALTIC_CHARSET 186
#define RUSSIAN_CHARSET 204
#define THAI_CHARSET 222
#define EASTEUROPE_CHARSET 238
#define OEM_CHARSET 255


// Direct3D enumerations the programs use by number (the values of DirectX 7/8, which the programs stored)
#define D3DBLEND_ZERO 1
#define D3DBLEND_ONE 2
#define D3DBLEND_SRCCOLOR 3
#define D3DBLEND_INVSRCCOLOR 4
#define D3DBLEND_SRCALPHA 5
#define D3DBLEND_INVSRCALPHA 6
#define D3DBLEND_DESTALPHA 7
#define D3DBLEND_INVDESTALPHA 8
#define D3DBLEND_DESTCOLOR 9
#define D3DBLEND_INVDESTCOLOR 10
#define D3DBLEND_SRCALPHASAT 11
#define D3DCMP_NEVER 1
#define D3DCMP_LESS 2
#define D3DCMP_EQUAL 3
#define D3DCMP_LESSEQUAL 4
#define D3DCMP_GREATER 5
#define D3DCMP_NOTEQUAL 6
#define D3DCMP_GREATEREQUAL 7
#define D3DCMP_ALWAYS 8
#define D3DSTENCILOP_KEEP 1
#define D3DSTENCILOP_ZERO 2
#define D3DSTENCILOP_REPLACE 3
#define D3DSTENCILOP_INCRSAT 4
#define D3DSTENCILOP_DECRSAT 5
#define D3DSTENCILOP_INVERT 6
#define D3DSTENCILOP_INCR 7
#define D3DSTENCILOP_DECR 8
#define D3DTADDRESS_WRAP 1
#define D3DTADDRESS_MIRROR 2
#define D3DTADDRESS_CLAMP 3
#define D3DTA_DIFFUSE 0
#define D3DTA_CURRENT 1
#define D3DTA_TEXTURE 2
#define D3DTA_TFACTOR 3
#define D3DTA_SPECULAR 4
#define D3DTOP_DISABLE 1
#define D3DTOP_SELECTARG1 2
#define D3DTOP_SELECTARG2 3
#define D3DTOP_MODULATE 4
#define D3DTOP_MODULATE2X 5
#define D3DTOP_MODULATE4X 6
#define D3DTOP_ADD 7
#define D3DTOP_BLENDDIFFUSEALPHA 12
#define D3DTOP_BLENDTEXTUREALPHA 13
#define D3DTOP_BLENDFACTORALPHA 14
#define D3DTOP_BLENDTEXTUREALPHAPM 15
#define D3DTOP_BLENDCURRENTALPHA 16


// OpenGL blending constants (the numbers of the OpenGL specification), used in tables of the 3D objects
#define GL_ZERO 0
#define GL_ONE 1
#define GL_SRC_COLOR 0x300
#define GL_ONE_MINUS_SRC_COLOR 0x301
#define GL_SRC_ALPHA 0x302
#define GL_ONE_MINUS_SRC_ALPHA 0x303
#define GL_DST_ALPHA 0x304
#define GL_ONE_MINUS_DST_ALPHA 0x305
#define GL_DST_COLOR 0x306
#define GL_ONE_MINUS_DST_COLOR 0x307
#define GL_SRC_ALPHA_SATURATE 0x308

#endif
