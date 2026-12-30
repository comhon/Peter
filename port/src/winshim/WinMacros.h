// Function-like macros of the Windows API that the editor uses.
#ifndef WINMACROS_H
#define WINMACROS_H

#define MAKEWPARAM(l, h)		((WPARAM)(DWORD)MAKELONG(l, h))
#define MAKELPARAM(l, h)		((LPARAM)(DWORD)MAKELONG(l, h))
#define MAKELRESULT(l, h)		((LRESULT)(DWORD)MAKELONG(l, h))
#define MAKEINTRESOURCE(i)		((LPSTR)((ULONG_PTR)((WORD)(i))))
#define MAKELANGID(p, s)		((((WORD)(s)) << 10) | (WORD)(p))
#define PRIMARYLANGID(lgid)		((WORD)(lgid) & 0x3ff)
#define SUBLANGID(lgid)			((WORD)(lgid) >> 10)
#define PALETTEINDEX(i)			((COLORREF)(0x01000000 | (DWORD)(WORD)(i)))
#define PALETTERGB(r, g, b)		(0x02000000 | RGB(r, g, b))
#define INDEXTOSTATEIMAGEMASK(i) ((i) << 12)
#define GetNextWindow(hWnd, uCmd) GetWindow(hWnd, uCmd)
#define ZeroMemory(p, n)		memset((p), 0, (n))
#define CopyMemory(d, s, n)		memcpy((d), (s), (n))
#define MoveMemory(d, s, n)		memmove((d), (s), (n))
#define FillMemory(d, n, f)		memset((d), (f), (n))
#define MAKEPOINTS(l)			(*((POINTS*)&(l)))
#define LOWORD_PTR(l)			((WORD)((DWORD_PTR)(l) & 0xffff))

#endif
