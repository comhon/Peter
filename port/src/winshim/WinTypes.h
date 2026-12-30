// Base types of the Windows API for the shim.  The sizes are the ones of 32 bit Windows (DWORD, LONG, BOOL are 32 bit);
// what holds a pointer (the parameters of messages, the handles) has the size of a pointer.  The rest of the types is in WinDecl.h (generated).
#ifndef WINTYPES_H
#define WINTYPES_H

#include <stdint.h>

typedef intptr_t		INT_PTR, *PINT_PTR;
typedef uintptr_t		UINT_PTR, *PUINT_PTR;
typedef intptr_t		LONG_PTR, *PLONG_PTR;
typedef uintptr_t		ULONG_PTR, *PULONG_PTR;
typedef ULONG_PTR		DWORD_PTR, *PDWORD_PTR;
typedef ULONG_PTR		SIZE_T, *PSIZE_T;
typedef int32_t			INT32;
typedef int16_t			INT16;
typedef int16_t			SHORT;
typedef uint16_t		USHORT;
typedef char			CHAR;
typedef unsigned char	UCHAR;
typedef BYTE*			PBYTE;
typedef LONG*			PLONG;
typedef DWORD*			LPDWORD;
typedef BOOL*			LPBOOL;
typedef void*			PVOID;
typedef const void*		LPCVOID;
typedef void*			HANDLE;
typedef HANDLE*			PHANDLE;
typedef DWORD			LCID;
typedef WORD			LANGID;
typedef WORD			ATOM;
typedef int				HFILE;
typedef DWORD			ACCESS_MASK;
typedef const WCHAR*	LPCWCH;
typedef const CHAR*		LPCCH;
typedef int				WINBOOL;

#define MAX_PATH		260
#define _MAX_PATH		260
#define CONST			const
#define CALLBACK
#define WINAPI
#define APIENTRY

#endif
