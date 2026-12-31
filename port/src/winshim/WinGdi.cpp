// Drawing of the Windows API on pixel buffers: bitmaps, brushes, pens, fonts, device contexts, lines, rectangles, text, copying of pictures.
// Everything is drawn in 32 bit pixels; the palettes of the old display modes are ignored (colors are given by their values).
#include "WinCore.h"
#include "WinSkin.h"
#include <math.h>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../../third_party/stb_truetype.h"

#ifndef PET_FONT_DIR
#define PET_FONT_DIR "fonts"
#endif
#define PETFONT(sym, file) \
	__asm__(".section .rodata\n.balign 16\n.global " #sym "\n" #sym ":\n.incbin \"" PET_FONT_DIR "/" file "\"\n.byte 0\n.previous\n"); \
	extern "C" const unsigned char sym[]
PETFONT(pwfont_sans_r, "LiberationSans-Regular.ttf");
PETFONT(pwfont_sans_b, "LiberationSans-Bold.ttf");
PETFONT(pwfont_sans_i, "LiberationSans-Italic.ttf");
PETFONT(pwfont_sans_bi, "LiberationSans-BoldItalic.ttf");
PETFONT(pwfont_serif_r, "LiberationSerif-Regular.ttf");
PETFONT(pwfont_serif_b, "LiberationSerif-Bold.ttf");
PETFONT(pwfont_serif_i, "LiberationSerif-Italic.ttf");
PETFONT(pwfont_serif_bi, "LiberationSerif-BoldItalic.ttf");
PETFONT(pwfont_mono_r, "LiberationMono-Regular.ttf");
PETFONT(pwfont_mono_b, "LiberationMono-Bold.ttf");
PETFONT(pwfont_mono_i, "LiberationMono-Italic.ttf");
PETFONT(pwfont_mono_bi, "LiberationMono-BoldItalic.ttf");
PETFONT(pwfont_rb_r, "Roboto-Regular.ttf");
PETFONT(pwfont_rb_b, "Roboto-Medium.ttf");
PETFONT(pwfont_rb_i, "Roboto-Italic.ttf");
PETFONT(pwfont_rb_bi, "Roboto-MediumItalic.ttf");

int PlatMultiToWide(int page, const char* src, int srcLen, WCHAR* dst, int dstLen);
int PlatCodePage();

// ---------------------------------------------------------------------------------------------------------------------- objects
uint32_t PetColor(COLORREF c) { return 0xff000000u | ((c & 0xff) << 16) | (c & 0xff00) | ((c >> 16) & 0xff); }

#include <unordered_set>
static std::unordered_set<const void*>& Live() { static std::unordered_set<const void*> s; return s; }
PetGdi::PetGdi(int k) : kind(k), stock(false) { Live().insert(this); }
PetGdi::~PetGdi() { Live().erase(this); }
bool PetIsGdi(const void* p) { return p && Live().count(p) != 0; }
static PetGdi* G(void* h) { return PetIsGdi(h) ? (PetGdi*)h : NULL; }
template <class T> static T* As(void* h, int kind) { PetGdi* g = G(h); return (g && g->kind == kind) ? (T*)g : NULL; }

HBITMAP CreateBitmap(int w, int h, UINT planes, UINT bpp, const void* bits)
{
	PetBitmap* b = new PetBitmap(w, h, bpp ? bpp : 1);
	if (bits && bpp == 1)
	{
		const BYTE* s = (const BYTE*)bits;
		int stride = ((w + 15) / 16) * 2;
		for (int y = 0; y < h; y++)
			for (int x = 0; x < w; x++)
				b->px[(size_t)y * w + x] = (s[y * stride + x / 8] & (0x80 >> (x & 7))) ? 0xffffffffu : 0xff000000u;
	}
	return (HBITMAP)b;
}

static void ColorTable(const BITMAPINFO* bi, int usage, std::vector<uint32_t>& t)
{
	int n = bi->bmiHeader.biClrUsed ? (int)bi->bmiHeader.biClrUsed : (bi->bmiHeader.biBitCount <= 8 ? (1 << bi->bmiHeader.biBitCount) : 0);
	t.resize(n);
	for (int i = 0; i < n; i++)
	{
		if (usage == 1) { t[i] = 0xff000000u | (i * 255 / (n > 1 ? n - 1 : 1)) * 0x010101u; continue; }		// DIB_PAL_COLORS: indices, not colors
		const RGBQUAD& q = bi->bmiColors[i];
		t[i] = 0xff000000u | (q.rgbRed << 16) | (q.rgbGreen << 8) | q.rgbBlue;
	}
}

// a bitmap from the data of a DIB (the header, the colors and the bits)
PetBitmap* PetBitmapFromDIB(const BITMAPINFO* bi, const void* bits, int usage)
{
	const BITMAPINFOHEADER& h = bi->bmiHeader;
	int w = h.biWidth, hh = h.biHeight < 0 ? -h.biHeight : h.biHeight;
	bool topdown = h.biHeight < 0;
	PetBitmap* b = new PetBitmap(w, hh, h.biBitCount);
	std::vector<uint32_t> tab;
	if (h.biBitCount <= 8)
	{
		ColorTable(bi, usage, tab);
		b->pal.resize(tab.size());
		for (size_t i = 0; i < tab.size(); i++) { b->pal[i].rgbRed = (tab[i] >> 16) & 255; b->pal[i].rgbGreen = (tab[i] >> 8) & 255; b->pal[i].rgbBlue = tab[i] & 255; b->pal[i].rgbReserved = 0; }
	}
	const BYTE* s = (const BYTE*)bits;
	int stride = ((w * h.biBitCount + 31) / 32) * 4;
	if (h.biCompression == BI_RLE8 && h.biBitCount == 8)
	{
		// RLE8: decoded into an index plane first
		std::vector<BYTE> idx((size_t)w * hh, 0);
		int x = 0, y = 0; size_t p = 0, size = h.biSizeImage ? h.biSizeImage : 0x7fffffff;
		while (y < hh && p + 1 < size)
		{
			BYTE c = s[p++], v = s[p++];
			if (c) { for (int k = 0; k < c && x < w; k++, x++) idx[(size_t)y * w + x] = v; }
			else if (v == 0) { x = 0; y++; }
			else if (v == 1) break;
			else if (v == 2) { x += s[p++]; y += s[p++]; }
			else { for (int k = 0; k < v; k++) { BYTE d = s[p + k]; if (x < w) idx[(size_t)y * w + x] = d; x++; } p += (v + 1) & ~1; }
		}
		for (int yy = 0; yy < hh; yy++)
			for (int xx = 0; xx < w; xx++)
				b->px[(size_t)(topdown ? yy : hh - 1 - yy) * w + xx] = tab.empty() ? 0xff000000u : tab[idx[(size_t)yy * w + xx] % tab.size()];
		return b;
	}
	for (int y = 0; y < hh; y++)
	{
		const BYTE* row = s + (size_t)y * stride;
		uint32_t* d = &b->px[(size_t)(topdown ? y : hh - 1 - y) * w];
		for (int x = 0; x < w; x++)
		{
			switch (h.biBitCount)
			{
			case 1: d[x] = tab[(row[x >> 3] >> (7 - (x & 7))) & 1]; break;
			case 4: d[x] = tab[(row[x >> 1] >> ((x & 1) ? 0 : 4)) & 15]; break;
			case 8: d[x] = tab.empty() ? 0xff000000u : tab[row[x] % tab.size()]; break;
			case 16: { unsigned v = row[x * 2] | (row[x * 2 + 1] << 8); d[x] = 0xff000000u | (((v >> 10) & 31) * 255 / 31) << 16 | (((v >> 5) & 31) * 255 / 31) << 8 | ((v & 31) * 255 / 31); break; }
			case 24: d[x] = 0xff000000u | (row[x * 3 + 2] << 16) | (row[x * 3 + 1] << 8) | row[x * 3]; break;
			case 32: d[x] = 0xff000000u | (row[x * 4 + 2] << 16) | (row[x * 4 + 1] << 8) | row[x * 4]; break;
			default: d[x] = 0xff000000u;
			}
		}
	}
	return b;
}

// the files .bmp, .ico and .cur (an icon or cursor: the picture with its mask in one DIB of the double height)
PetBitmap* PetBitmapFromFile(const unsigned char* data, size_t size, bool isIcon, int* hotX, int* hotY)
{
	if (size < 14) return NULL;
	if (!isIcon && data[0] == 'B' && data[1] == 'M')
	{
		const BITMAPINFO* bi = (const BITMAPINFO*)(data + 14);
		DWORD off = *(const DWORD*)(data + 10);
		return PetBitmapFromDIB(bi, data + off, 0);
	}
	if (size < 22) return NULL;
	int count = data[4] | (data[5] << 8), best = 0, bestw = -1;
	for (int i = 0; i < count; i++)
	{
		const unsigned char* e = data + 6 + 16 * i;
		int w = e[0] ? e[0] : 256;
		if (w > bestw && w <= 64) { bestw = w; best = i; }
	}
	const unsigned char* e = data + 6 + 16 * best;
	if (hotX) *hotX = e[4] | (e[5] << 8);
	if (hotY) *hotY = e[6] | (e[7] << 8);
	DWORD off = e[12] | (e[13] << 8) | (e[14] << 16) | ((DWORD)e[15] << 24);
	if (off >= size) return NULL;
	BITMAPINFO* bi = (BITMAPINFO*)(data + off);
	int w = bi->bmiHeader.biWidth, h = bi->bmiHeader.biHeight / 2;
	BITMAPINFO tmp[1 + 256 + 4];
	int nclr = bi->bmiHeader.biClrUsed ? (int)bi->bmiHeader.biClrUsed : (bi->bmiHeader.biBitCount <= 8 ? 1 << bi->bmiHeader.biBitCount : 0);
	size_t hdr = sizeof(BITMAPINFOHEADER) + nclr * 4;
	memcpy(tmp, bi, hdr);
	tmp[0].bmiHeader.biHeight = h;
	const BYTE* bits = (const BYTE*)bi + hdr;
	PetBitmap* b = PetBitmapFromDIB(tmp, bits, 0);
	int stride = ((w * bi->bmiHeader.biBitCount + 31) / 32) * 4;
	const BYTE* mask = bits + (size_t)stride * h;
	int mstride = ((w + 31) / 32) * 4;
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
			if (mask[(size_t)y * mstride + (x >> 3)] & (0x80 >> (x & 7))) b->px[(size_t)(h - 1 - y) * w + x] &= 0x00ffffffu;
	return b;
}

HBRUSH CreateSolidBrush(COLORREF c) { PetBrush* b = new PetBrush(); b->color = c; return (HBRUSH)b; }
HBRUSH CreatePatternBrush(HBITMAP bm) { PetBrush* b = new PetBrush(); b->pattern = As<PetBitmap>(bm, GDI_BITMAP); return (HBRUSH)b; }
HPEN CreatePen(int style, int width, COLORREF c) { PetPen* p = new PetPen(); p->style = style; p->width = width ? width : 1; p->color = c; return (HPEN)p; }
HPALETTE CreatePalette(const LOGPALETTE* lp)
{
	PetPalette* p = new PetPalette();
	for (int i = 0; i < lp->palNumEntries; i++) p->e.push_back(lp->palPalEntry[i]);
	return (HPALETTE)p;
}

static int FaceOf(const char* name, BYTE pitch)
{
	std::string n = name;
	for (size_t i = 0; i < n.size(); i++) n[i] = (char)tolower((unsigned char)n[i]);
	if (n.find("courier") != std::string::npos || n.find("fixed") != std::string::npos || n.find("terminal") != std::string::npos ||
		n.find("mono") != std::string::npos || n.find("consolas") != std::string::npos || n.find("lucida console") != std::string::npos) return 2;
	if (n.find("times") != std::string::npos || n.find("serif") != std::string::npos && n.find("sans") == std::string::npos || n.find("georgia") != std::string::npos ||
		n.find("garamond") != std::string::npos || n.find("book") != std::string::npos) return 1;
	if ((pitch & 3) == 1 && n.empty()) return 2;		// FIXED_PITCH
	return 0;
}
static int CharsetToPage(int cs)
{
	switch (cs)
	{
	case 238: return 1250; case 204: return 1251; case 0: case 1: return 0; /* ANSI and default: the code page of the system (its language), as in Windows */ case 161: return 1253; case 162: return 1254; case 177: return 1255;
	case 178: return 1256; case 186: return 1257; case 163: return 1258; default: return 0;
	}
}
static void SetupFont(PetFont* f)
{
	f->face = FaceOf(f->lf.lfFaceName, f->lf.lfPitchAndFamily);
	f->style = (f->lf.lfWeight >= 600 ? 1 : 0) | (f->lf.lfItalic ? 2 : 0);
	int h = f->lf.lfHeight;
	f->pixels = h < 0 ? -h : (h == 0 ? 12 : h * 85 / 100);		// a positive height includes the line gap
	if (f->pixels < 4) f->pixels = 4;
	f->codepage = CharsetToPage(f->lf.lfCharSet);
}
HFONT CreateFont(int h, int w, int esc, int ori, int weight, DWORD italic, DWORD under, DWORD strike, DWORD cs, DWORD op, DWORD clip, DWORD q, DWORD pitch, LPCSTR face)
{
	PetFont* f = new PetFont();
	f->lf.lfHeight = h; f->lf.lfWidth = w; f->lf.lfWeight = weight ? weight : 400; f->lf.lfItalic = (BYTE)italic; f->lf.lfUnderline = (BYTE)under;
	f->lf.lfStrikeOut = (BYTE)strike; f->lf.lfCharSet = (BYTE)cs; f->lf.lfPitchAndFamily = (BYTE)pitch;
	if (face) strncpy(f->lf.lfFaceName, face, 31);
	SetupFont(f);
	return (HFONT)f;
}

// stock objects
HGDIOBJ GetStockObject(int id)
{
	static PetGdi* stock[20];
	if (id < 0 || id >= 20) return NULL;
	if (!stock[id])
	{
		switch (id)
		{
		case 0: { PetBrush* b = new PetBrush(); b->color = 0xffffff; stock[id] = b; break; }					// WHITE_BRUSH
		case 1: { PetBrush* b = new PetBrush(); b->color = 0xc0c0c0; stock[id] = b; break; }
		case 2: { PetBrush* b = new PetBrush(); b->color = 0x808080; stock[id] = b; break; }
		case 3: { PetBrush* b = new PetBrush(); b->color = 0x404040; stock[id] = b; break; }
		case 4: { PetBrush* b = new PetBrush(); b->color = 0x000000; stock[id] = b; break; }					// BLACK_BRUSH
		case 5: { PetBrush* b = new PetBrush(); b->hollow = true; stock[id] = b; break; }					// NULL_BRUSH
		case 6: { PetPen* p = new PetPen(); p->color = 0xffffff; stock[id] = p; break; }
		case 7: { PetPen* p = new PetPen(); p->color = 0; stock[id] = p; break; }
		case 8: { PetPen* p = new PetPen(); p->style = 5; stock[id] = p; break; }							// NULL_PEN
		case 17: case 13: case 16: case 11: case 10: case 14: case 15: case 12:
		{
			PetFont* f = new PetFont();
			bool fixed = (id == 10 || id == 16);	// OEM_FIXED_FONT, SYSTEM_FIXED_FONT
			strcpy(f->lf.lfFaceName, fixed ? "Courier" : "MS Sans Serif");
			f->lf.lfHeight = -11; f->lf.lfWeight = (id == 13) ? 700 : 400;	// SYSTEM_FONT is bold in the old Windows
			f->lf.lfPitchAndFamily = fixed ? 1 : 0;
			SetupFont(f); if (fixed) { f->face = 2; f->pixels = 12; }
			stock[id] = f; break;
		}
		case 18: stock[id] = new PetPalette(); break;
		default: { PetBrush* b = new PetBrush(); b->color = 0xc0c0c0; stock[id] = b; }
		}
		stock[id]->stock = true;
	}
	return (HGDIOBJ)stock[id];
}

BOOL DeleteObject(HGDIOBJ h)
{
	PetGdi* g = G(h);
	if (!g || g->stock) return TRUE;
	delete g;
	return TRUE;
}
int GetObject(HGDIOBJ h, int n, LPVOID out)
{
	PetGdi* g = G(h);
	if (!g || !out) return 0;
	if (g->kind == GDI_BITMAP)
	{
		PetBitmap* b = (PetBitmap*)g; BITMAP bm;
		memset(&bm, 0, sizeof(bm));
		bm.bmWidth = b->w; bm.bmHeight = b->h; bm.bmPlanes = 1; bm.bmBitsPixel = (WORD)(b->bpp ? b->bpp : 32); bm.bmWidthBytes = (LONG)(((b->w * bm.bmBitsPixel + 31) / 32) * 4);
		if (n >= (int)sizeof(bm)) { memcpy(out, &bm, sizeof(bm)); return sizeof(bm); }
		return 0;
	}
	if (g->kind == GDI_FONT) { PetFont* f = (PetFont*)g; int c = n < (int)sizeof(LOGFONT) ? n : (int)sizeof(LOGFONT); memcpy(out, &f->lf, c); return c; }
	return 0;
}

// ---------------------------------------------------------------------------------------------------------------------- device contexts
static std::vector<PetDC*> DCs;
HDC CreateCompatibleDC(HDC) { PetDC* dc = new PetDC(); dc->bmp = NULL; return (HDC)dc; }
BOOL DeleteDC(HDC h) { delete (PetDC*)h; return TRUE; }

HGDIOBJ SelectObject(HDC h, HGDIOBJ o)
{
	PetDC* dc = (PetDC*)h; PetGdi* g = G(o);
	if (!dc || !g) return NULL;
	switch (g->kind)
	{
	case GDI_BITMAP: { PetBitmap* old = dc->bmp; dc->bmp = (PetBitmap*)g; if (!dc->wnd) { dc->clip.left = dc->clip.top = 0; dc->clip.right = dc->bmp->w; dc->clip.bottom = dc->bmp->h; } return (HGDIOBJ)old; }
	case GDI_BRUSH: { PetBrush* old = dc->brush; dc->brush = (PetBrush*)g; return (HGDIOBJ)old; }
	case GDI_PEN: { PetPen* old = dc->pen; dc->pen = (PetPen*)g; return (HGDIOBJ)old; }
	case GDI_FONT: { PetFont* old = dc->font; dc->font = (PetFont*)g; return (HGDIOBJ)old; }
	}
	return NULL;
}
HPALETTE SelectPalette(HDC h, HPALETTE p, BOOL) { PetDC* dc = (PetDC*)h; PetPalette* old = dc->pal; dc->pal = As<PetPalette>(p, GDI_PALETTE); return (HPALETTE)old; }
UINT RealizePalette(HDC) { return 0; }
COLORREF SetTextColor(HDC h, COLORREF c) { PetDC* dc = (PetDC*)h; COLORREF o = dc->textColor; dc->textColor = c; return o; }
COLORREF SetBkColor(HDC h, COLORREF c) { PetDC* dc = (PetDC*)h; COLORREF o = dc->bkColor; dc->bkColor = c; return o; }
int SetBkMode(HDC h, int m) { PetDC* dc = (PetDC*)h; int o = dc->bkMode; dc->bkMode = m; return o; }
UINT SetTextAlign(HDC h, UINT a) { PetDC* dc = (PetDC*)h; UINT o = dc->textAlign; dc->textAlign = a; return o; }

extern PetTarget PetWindowTarget(PetDC* dc);		// WinWnd.cpp: the pixels of the top-level window a window context draws into
// the pixels a context draws into: of its bitmap, or of the top-level window of a window context
PetTarget PetDCTarget(PetDC* dc)
{
	if (dc->wnd) return PetWindowTarget(dc);
	PetTarget t = { NULL, 0, 0 };
	if (dc->bmp) { t.px = dc->bmp->px.data(); t.w = dc->bmp->w; t.h = dc->bmp->h; }
	return t;
}

// ---------------------------------------------------------------------------------------------------------------------- primitives
static inline bool InClip(const PetDC* dc, int x, int y) { return x >= dc->clip.left && y >= dc->clip.top && x < dc->clip.right && y < dc->clip.bottom; }

static PetTarget TargetOf(PetDC* dc) { return PetDCTarget(dc); }

static inline void Put(PetTarget& t, PetDC* dc, int x, int y, uint32_t c)
{
	if (x < 0 || y < 0 || x >= t.w || y >= t.h || !InClip(dc, x, y)) return;
	t.px[(size_t)y * t.w + x] = c;
}

void PetFill(PetDC* dc, int x, int y, int w, int h, COLORREF color)
{
	PetTarget t = TargetOf(dc);
	if (!t.px) return;
	int x0 = x + dc->ox, y0 = y + dc->oy, x1 = x0 + w, y1 = y0 + h;
	if (x0 < dc->clip.left) x0 = dc->clip.left; if (y0 < dc->clip.top) y0 = dc->clip.top;
	if (x1 > dc->clip.right) x1 = dc->clip.right; if (y1 > dc->clip.bottom) y1 = dc->clip.bottom;
	if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > t.w) x1 = t.w; if (y1 > t.h) y1 = t.h;
	uint32_t c = PetColor(color);
	for (int yy = y0; yy < y1; yy++) { uint32_t* p = t.px + (size_t)yy * t.w; for (int xx = x0; xx < x1; xx++) p[xx] = c; }
}
// one pixel with an alpha channel (the shapes of the Material skin, WinSkin.cpp)
void PetBlendPixel(PetDC* dc, int x, int y, COLORREF color, unsigned a)
{
	PetTarget t = TargetOf(dc);
	if (!t.px || a == 0) return;
	int px = x + dc->ox, py = y + dc->oy;
	if (px < 0 || py < 0 || px >= t.w || py >= t.h || !InClip(dc, px, py)) return;
	uint32_t c = PetColor(color);
	if (a >= 255) { t.px[(size_t)py * t.w + px] = c; return; }
	uint32_t d = t.px[(size_t)py * t.w + px];
	uint32_t r = (((c >> 16) & 255) * a + ((d >> 16) & 255) * (255 - a)) / 255;
	uint32_t g = (((c >> 8) & 255) * a + ((d >> 8) & 255) * (255 - a)) / 255;
	uint32_t b = ((c & 255) * a + (d & 255) * (255 - a)) / 255;
	t.px[(size_t)py * t.w + px] = 0xff000000u | (r << 16) | (g << 8) | b;
}

static void FillWithBrush(PetDC* dc, const RECT& r, PetBrush* br)
{
	if (!br || br->hollow) return;
	if (!br->pattern) { PetFill(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, br->color); return; }
	PetTarget t = TargetOf(dc);
	const PetBitmap* p = br->pattern;
	for (int y = r.top; y < r.bottom; y++)
		for (int x = r.left; x < r.right; x++)
			Put(t, dc, x + dc->ox, y + dc->oy, p->px[(size_t)(((y % p->h) + p->h) % p->h) * p->w + ((x % p->w) + p->w) % p->w]);
}
int FillRect(HDC h, const RECT* r, HBRUSH b)
{
	PetDC* dc = (PetDC*)h; PetBrush* br = As<PetBrush>(b, GDI_BRUSH);
	if (!br)		// a system color index + 1
	{
		extern DWORD GetSysColor(int);
		static PetBrush tmp; tmp.hollow = false; tmp.pattern = NULL; tmp.color = GetSysColor((int)(intptr_t)b - 1); br = &tmp;
	}
	FillWithBrush(dc, *r, br);
	return 1;
}
int FrameRect(HDC h, const RECT* r, HBRUSH b)
{
	PetDC* dc = (PetDC*)h; PetBrush* br = As<PetBrush>(b, GDI_BRUSH);
	if (!br) return 0;
	RECT t;
	t = *r; t.bottom = t.top + 1; FillWithBrush(dc, t, br);
	t = *r; t.top = t.bottom - 1; FillWithBrush(dc, t, br);
	t = *r; t.right = t.left + 1; FillWithBrush(dc, t, br);
	t = *r; t.left = t.right - 1; FillWithBrush(dc, t, br);
	return 1;
}
BOOL PatBlt(HDC h, int x, int y, int w, int hh, DWORD rop)
{
	PetDC* dc = (PetDC*)h;
	RECT r = { x, y, x + w, y + hh };
	if (rop == 0x00F00021) FillWithBrush(dc, r, dc->brush);							// PATCOPY
	else if (rop == 0x00000042) PetFill(dc, x, y, w, hh, 0);						// BLACKNESS
	else if (rop == 0x00FF0062) PetFill(dc, x, y, w, hh, 0xffffff);					// WHITENESS
	else if (rop == 0x005A0049)														// PATINVERT
	{
		PetTarget t = TargetOf(dc);
		uint32_t c = dc->brush ? PetColor(dc->brush->color) : 0xffffffffu;
		for (int yy = y; yy < y + hh; yy++) for (int xx = x; xx < x + w; xx++)
		{
			int px = xx + dc->ox, py = yy + dc->oy;
			if (px >= 0 && py >= 0 && px < t.w && py < t.h && InClip(dc, px, py)) t.px[(size_t)py * t.w + px] ^= (c & 0x00ffffffu);
		}
	}
	else if (rop == 0x00550009)														// DSTINVERT
	{
		PetTarget t = TargetOf(dc);
		for (int yy = y; yy < y + hh; yy++) for (int xx = x; xx < x + w; xx++)
		{
			int px = xx + dc->ox, py = yy + dc->oy;
			if (px >= 0 && py >= 0 && px < t.w && py < t.h && InClip(dc, px, py)) t.px[(size_t)py * t.w + px] ^= 0x00ffffffu;
		}
	}
	return TRUE;
}

COLORREF GetPixel(HDC h, int x, int y)
{
	PetDC* dc = (PetDC*)h; PetTarget t = TargetOf(dc);
	x += dc->ox; y += dc->oy;
	if (!t.px || x < 0 || y < 0 || x >= t.w || y >= t.h) return 0xffffffff;
	uint32_t c = t.px[(size_t)y * t.w + x];
	return ((c >> 16) & 0xff) | (c & 0xff00) | ((c & 0xff) << 16);
}

BOOL MoveToEx(HDC h, int x, int y, LPPOINT old)
{
	PetDC* dc = (PetDC*)h;
	if (old) { old->x = dc->px; old->y = dc->py; }
	dc->px = x; dc->py = y;
	return TRUE;
}
BOOL LineTo(HDC h, int x, int y)
{
	PetDC* dc = (PetDC*)h; PetTarget t = TargetOf(dc);
	if (!dc->pen || dc->pen->style == 5) { dc->px = x; dc->py = y; return TRUE; }
	uint32_t c = PetColor(dc->pen->color);
	int x0 = dc->px, y0 = dc->py, dx = abs(x - x0), dy = -abs(y - y0), sx = x0 < x ? 1 : -1, sy = y0 < y ? 1 : -1, err = dx + dy;
	int wdt = dc->pen->width;
	for (;;)
	{
		for (int i = 0; i < wdt; i++) for (int j = 0; j < wdt; j++) Put(t, dc, x0 + dc->ox + i, y0 + dc->oy + j, c);
		if (x0 == x && y0 == y) break;
		int e2 = 2 * err;
		if (e2 >= dy) { err += dy; x0 += sx; }
		if (e2 <= dx) { err += dx; y0 += sy; }
	}
	dc->px = x; dc->py = y;
	return TRUE;
}

BOOL DrawFocusRect(HDC h, const RECT* r)
{
	PetDC* dc = (PetDC*)h; PetTarget t = TargetOf(dc);
	for (int x = r->left; x < r->right; x++) for (int k = 0; k < 2; k++)
	{
		int y = k ? r->bottom - 1 : r->top;
		if (((x + y) & 1) == 0) { int px = x + dc->ox, py = y + dc->oy; if (px >= 0 && py >= 0 && px < t.w && py < t.h && InClip(dc, px, py)) t.px[(size_t)py * t.w + px] ^= 0x00ffffffu; }
	}
	for (int y = r->top + 1; y < r->bottom - 1; y++) for (int k = 0; k < 2; k++)
	{
		int x = k ? r->right - 1 : r->left;
		if (((x + y) & 1) == 0) { int px = x + dc->ox, py = y + dc->oy; if (px >= 0 && py >= 0 && px < t.w && py < t.h && InClip(dc, px, py)) t.px[(size_t)py * t.w + px] ^= 0x00ffffffu; }
	}
	return TRUE;
}

// the 3D edges of the old Windows (COLOR_BTNFACE, COLOR_3DHILIGHT ...)
extern DWORD GetSysColor(int);
BOOL DrawEdge(HDC h, LPRECT r, UINT edge, UINT flags)
{
	PetDC* dc = (PetDC*)h;
	if (PetSkinOn())
	{
		// the Material look has no 3D edges: a thin line (the sunken edge of a field a little stronger), a fill for BF_MIDDLE
		bool sunken = (edge & (2 | 8)) != 0 && !(edge & 5);
		COLORREF line = PetSkinColor(sunken ? SK_OUTLINEVAR : SK_OUTLINEVAR);
		int w = r->right - r->left, hh = r->bottom - r->top;
		if (flags & 0x800) PetFill(dc, r->left, r->top, w, hh, GetSysColor(15));
		if (flags & 0x1) PetFill(dc, r->left, r->top, 1, hh, line);
		if (flags & 0x2) PetFill(dc, r->left, r->top, w, 1, line);
		if (flags & 0x4) PetFill(dc, r->right - 1, r->top, 1, hh, line);
		if (flags & 0x8) PetFill(dc, r->left, r->bottom - 1, w, 1, line);
		return TRUE;
	}
	COLORREF hi = GetSysColor(20), lo = GetSysColor(16), dk = GetSysColor(21), lt = GetSysColor(22), face = GetSysColor(15);	// 3DHILIGHT, 3DSHADOW, 3DDKSHADOW, 3DLIGHT, BTNFACE
	bool sunken = (edge & (2 | 8)) != 0 && !(edge & 5);
	COLORREF tl = sunken ? lo : hi, br = sunken ? hi : dk, tl2 = sunken ? dk : lt, br2 = sunken ? lt : lo;
	int w = r->right - r->left, hh = r->bottom - r->top;
	if (flags & 0x1) PetFill(dc, r->left, r->top, 1, hh, tl);
	if (flags & 0x2) PetFill(dc, r->left, r->top, w, 1, tl);
	if (flags & 0x4) PetFill(dc, r->right - 1, r->top, 1, hh, br);
	if (flags & 0x8) PetFill(dc, r->left, r->bottom - 1, w, 1, br);
	if ((flags & 0xF) == 0xF && w > 2 && hh > 2)
	{
		PetFill(dc, r->left + 1, r->top + 1, 1, hh - 2, tl2); PetFill(dc, r->left + 1, r->top + 1, w - 2, 1, tl2);
		PetFill(dc, r->right - 2, r->top + 1, 1, hh - 2, br2); PetFill(dc, r->left + 1, r->bottom - 2, w - 2, 1, br2);
		if (flags & 0x800) PetFill(dc, r->left + 2, r->top + 2, w - 4, hh - 4, face);		// BF_MIDDLE
	}
	return TRUE;
}
BOOL DrawFrameControl(HDC h, LPRECT r, UINT type, UINT state)
{
	PetDC* dc = (PetDC*)h;
	RECT e = *r;
	PetFill(dc, r->left, r->top, r->right - r->left, r->bottom - r->top, GetSysColor(15));
	DrawEdge(h, &e, (state & 0x4000) ? 2 : 4, 0xF | 0x1000);
	return TRUE;
}

// ---------------------------------------------------------------------------------------------------------------------- text
struct FaceKey { int face, style, pixels; bool operator<(const FaceKey& o) const { return face != o.face ? face < o.face : style != o.style ? style < o.style : pixels < o.pixels; } };
struct Glyph { int w, h, xoff, yoff, adv; std::vector<unsigned char> a; };
static stbtt_fontinfo FontInfo[12];
static bool FontInit[12];
static std::map<std::pair<int, std::pair<int, unsigned> >, Glyph> GlyphCache;		// (font id, (pixels, code)) -> glyph

static const unsigned char* FontData(int face, int style)
{
	static const unsigned char* tab[12] = { pwfont_sans_r, pwfont_sans_b, pwfont_sans_i, pwfont_sans_bi, pwfont_serif_r, pwfont_serif_b, pwfont_serif_i, pwfont_serif_bi,
		pwfont_mono_r, pwfont_mono_b, pwfont_mono_i, pwfont_mono_bi };
	if (PetSkinOn())
	{
		// the Material look has Roboto instead of the sans serif face (the serif and the fixed pitch faces stay)
		static const unsigned char* rb[4] = { pwfont_rb_r, pwfont_rb_b, pwfont_rb_i, pwfont_rb_bi };
		if (face == 0) return rb[style & 3];
	}
	return tab[face * 4 + style];
}
static stbtt_fontinfo* Info(PetFont* f)
{
	int id = f->face * 4 + f->style;
	if (!FontInit[id]) { stbtt_InitFont(&FontInfo[id], FontData(f->face, f->style), 0); FontInit[id] = true; }
	return &FontInfo[id];
}
static const Glyph& GetGlyph(PetFont* f, unsigned code)
{
	std::pair<int, std::pair<int, unsigned> > key(f->face * 4 + f->style, std::make_pair(f->pixels, code));
	std::map<std::pair<int, std::pair<int, unsigned> >, Glyph>::iterator it = GlyphCache.find(key);
	if (it != GlyphCache.end()) return it->second;
	Glyph g; stbtt_fontinfo* fi = Info(f);
	float sc = stbtt_ScaleForMappingEmToPixels(fi, (float)f->pixels);
	int adv, lsb; stbtt_GetCodepointHMetrics(fi, code, &adv, &lsb);
	g.adv = (int)(adv * sc + 0.5f);
	int x0, y0, x1, y1; stbtt_GetCodepointBitmapBox(fi, code, sc, sc, &x0, &y0, &x1, &y1);
	g.w = x1 - x0; g.h = y1 - y0; g.xoff = x0; g.yoff = y0;
	if (g.w > 0 && g.h > 0) { g.a.resize((size_t)g.w * g.h); stbtt_MakeCodepointBitmap(fi, g.a.data(), g.w, g.h, g.w, sc, sc, code); }
	return GlyphCache[key] = g;
}
void PetFontMetrics(PetFont* f, int* ascent, int* descent, int* height, int* avg)
{
	stbtt_fontinfo* fi = Info(f);
	float sc = stbtt_ScaleForMappingEmToPixels(fi, (float)f->pixels);
	int a, d, g; stbtt_GetFontVMetrics(fi, &a, &d, &g);
	int asc = (int)(a * sc + 0.5f), desc = (int)(-d * sc + 0.5f);
	if (ascent) *ascent = asc; if (descent) *descent = desc; if (height) *height = asc + desc;
	if (avg) *avg = GetGlyph(f, 'x').adv;
}

static unsigned UnicodeOf(PetFont* f, unsigned char c)
{
	if (c < 128) return c;
	int page = f->codepage ? f->codepage : PlatCodePage();
	WCHAR w[2] = { 0, 0 };
	char s[2] = { (char)c, 0 };
	if (PlatMultiToWide(page, s, 1, w, 2) > 0 && w[0]) return w[0];
	return c;
}
int PetTextWidthRaw(PetFont* f, const char* text, int len)
{
	int w = 0;
	for (int i = 0; i < len; i++)
	{
		unsigned char c = (unsigned char)text[i];
		if (c == '\t') { w += GetGlyph(f, ' ').adv * 8; continue; }
		w += GetGlyph(f, UnicodeOf(f, c)).adv;
	}
	return w;
}
void PetDrawTextRaw(PetDC* dc, int x, int y, const char* text, int len, COLORREF fg, bool opaque)
{
	PetFont* f = dc->font ? dc->font : (PetFont*)GetStockObject(17);
	PetTarget t = TargetOf(dc);
	if (!t.px) return;
	int asc, desc, hgt, avg; PetFontMetrics(f, &asc, &desc, &hgt, &avg);
	int total = PetTextWidthRaw(f, text, len);
	if (opaque) PetFill(dc, x, y, total, hgt, dc->bkColor);
	uint32_t c = PetColor(fg);
	int pen = x;
	for (int i = 0; i < len; i++)
	{
		unsigned char ch = (unsigned char)text[i];
		if (ch == '\t') { pen += GetGlyph(f, ' ').adv * 8; continue; }
		const Glyph& g = GetGlyph(f, UnicodeOf(f, ch));
		for (int gy = 0; gy < g.h; gy++)
			for (int gx = 0; gx < g.w; gx++)
			{
				unsigned a = g.a[(size_t)gy * g.w + gx];
				if (!a) continue;
				int px = pen + g.xoff + gx + dc->ox, py = y + asc + g.yoff + gy + dc->oy;
				if (px < 0 || py < 0 || px >= t.w || py >= t.h || !InClip(dc, px, py)) continue;
				uint32_t d = t.px[(size_t)py * t.w + px];
				uint32_t r = (((c >> 16) & 255) * a + ((d >> 16) & 255) * (255 - a)) / 255;
				uint32_t gg = (((c >> 8) & 255) * a + ((d >> 8) & 255) * (255 - a)) / 255;
				uint32_t b = ((c & 255) * a + (d & 255) * (255 - a)) / 255;
				t.px[(size_t)py * t.w + px] = 0xff000000u | (r << 16) | (gg << 8) | b;
			}
		pen += g.adv;
	}
	if (f->lf.lfUnderline) PetFill(dc, x, y + asc + 1, total, 1, fg);
	if (f->lf.lfStrikeOut) PetFill(dc, x, y + asc * 2 / 3, total, 1, fg);
}

static int AlignedY(PetDC* dc, int y, int asc, int hg) { int v = dc->textAlign & 24; return v == 24 ? y - asc : (v == 8 ? y - hg : y); }		// TA_BASELINE, TA_BOTTOM
static int AlignedX(PetDC* dc, int x, int w) { if ((dc->textAlign & 6) == 6) return x - w / 2; if (dc->textAlign & 2) return x - w; return x; }
BOOL TextOut(HDC h, int x, int y, LPCSTR s, int n)
{
	PetDC* dc = (PetDC*)h;
	PetFont* f = dc->font ? dc->font : (PetFont*)GetStockObject(17);
	int w = PetTextWidthRaw(f, s, n);
	int asc, desc, hg, avg; PetFontMetrics(f, &asc, &desc, &hg, &avg);
	y = AlignedY(dc, y, asc, hg);
	PetDrawTextRaw(dc, AlignedX(dc, x, w), y, s, n, dc->textColor, dc->bkMode == 2);
	return TRUE;
}
BOOL ExtTextOut(HDC h, int x, int y, UINT opt, const RECT* r, LPCSTR s, UINT n, const INT*)
{
	PetDC* dc = (PetDC*)h;
	if ((opt & 2) && r) PetFill(dc, r->left, r->top, r->right - r->left, r->bottom - r->top, dc->bkColor);		// ETO_OPAQUE
	if (s && n)
	{
		PetClipTemp:;
		PetDC copy = *dc;
		if ((opt & 4) && r) { RECT c = { r->left + dc->ox, r->top + dc->oy, r->right + dc->ox, r->bottom + dc->oy }; if (c.left > copy.clip.left) copy.clip.left = c.left; if (c.top > copy.clip.top) copy.clip.top = c.top; if (c.right < copy.clip.right) copy.clip.right = c.right; if (c.bottom < copy.clip.bottom) copy.clip.bottom = c.bottom; }
		PetFont* f = dc->font ? dc->font : (PetFont*)GetStockObject(17);
		int w = PetTextWidthRaw(f, s, n);
		copy.bkMode = (opt & 2) ? 1 : dc->bkMode;
		int asc, desc, hg, avg; PetFontMetrics(f, &asc, &desc, &hg, &avg);
		PetDrawTextRaw(&copy, AlignedX(dc, x, w), AlignedY(dc, y, asc, hg), s, n, dc->textColor, copy.bkMode == 2);
	}
	return TRUE;
}
BOOL GetTextMetrics(HDC h, LPTEXTMETRIC tm)
{
	PetDC* dc = (PetDC*)h;
	PetFont* f = dc->font ? dc->font : (PetFont*)GetStockObject(17);
	int asc, desc, hg, avg; PetFontMetrics(f, &asc, &desc, &hg, &avg);
	memset(tm, 0, sizeof(*tm));
	tm->tmHeight = hg; tm->tmAscent = asc; tm->tmDescent = desc; tm->tmAveCharWidth = avg; tm->tmMaxCharWidth = avg * 2;
	tm->tmWeight = f->lf.lfWeight; tm->tmItalic = f->lf.lfItalic; tm->tmPitchAndFamily = (f->face == 2) ? 1 : 0; tm->tmCharSet = f->lf.lfCharSet;
	tm->tmFirstChar = 32; tm->tmLastChar = 255; tm->tmDefaultChar = '?'; tm->tmBreakChar = ' ';
	return TRUE;
}
int DrawText(HDC h, LPCSTR s, int n, LPRECT r, UINT fmt)
{
	PetDC* dc = (PetDC*)h;
	PetFont* f = dc->font ? dc->font : (PetFont*)GetStockObject(17);
	if (n < 0) n = (int)strlen(s);
	int asc, desc, hg, avg; PetFontMetrics(f, &asc, &desc, &hg, &avg);
	// lines (a line break at the end of a line or at the width of the rectangle)
	std::vector<std::pair<int, int> > lines;		// (start, length)
	int width = r->right - r->left;
	bool wrap = (fmt & 0x10) != 0 && !(fmt & 0x20);		// DT_WORDBREAK without DT_SINGLELINE
	int start = 0;
	while (start <= n)
	{
		int e = start; int lastSpace = -1;
		while (e < n && s[e] != '\n')
		{
			if (s[e] == ' ') lastSpace = e;
			if (wrap && PetTextWidthRaw(f, s + start, e - start + 1) > width && e > start) { if (lastSpace > start) { e = lastSpace; } break; }
			e++;
		}
		int len = e - start;
		if (len > 0 && s[start + len - 1] == '\r') len--;
		lines.push_back(std::make_pair(start, len));
		if (e < n && (s[e] == '\n' || s[e] == ' ')) e++;
		if (e == start) e++;
		start = e;
		if (fmt & 0x20) break;
		if (start >= n) break;
	}
	int total = (int)lines.size() * hg, maxw = 0;
	for (size_t i = 0; i < lines.size(); i++) { int w = PetTextWidthRaw(f, s + lines[i].first, lines[i].second); if (w > maxw) maxw = w; }
	if (fmt & 0x400)	// DT_CALCRECT
	{
		r->right = r->left + (wrap ? width : maxw); r->bottom = r->top + total;
		return total;
	}
	int y = r->top;
	if (fmt & 4) y = r->top + (r->bottom - r->top - total) / 2;		// DT_VCENTER
	else if (fmt & 8) y = r->bottom - total;						// DT_BOTTOM
	PetDC copy = *dc;
	if (!(fmt & 0x100))													// no DT_NOCLIP: the clip is the rectangle
	{
		RECT c = { r->left + dc->ox, r->top + dc->oy, r->right + dc->ox, r->bottom + dc->oy };
		if (c.left > copy.clip.left) copy.clip.left = c.left; if (c.top > copy.clip.top) copy.clip.top = c.top;
		if (c.right < copy.clip.right) copy.clip.right = c.right; if (c.bottom < copy.clip.bottom) copy.clip.bottom = c.bottom;
	}
	for (size_t i = 0; i < lines.size(); i++)
	{
		int w = PetTextWidthRaw(f, s + lines[i].first, lines[i].second);
		int x = r->left;
		if (fmt & 1) x = r->left + (width - w) / 2; else if (fmt & 2) x = r->right - w;
		// the & before a letter underlines it (not with DT_NOPREFIX)
		std::string t(s + lines[i].first, lines[i].second);
		int ul = -1;
		if (!(fmt & 0x800))
		{
			for (size_t k = 0; k < t.size(); k++) if (t[k] == '&') { if (k + 1 < t.size() && t[k + 1] == '&') t.erase(k, 1); else { t.erase(k, 1); ul = (int)k; } break; }
			w = PetTextWidthRaw(f, t.data(), (int)t.size());
			if (fmt & 1) x = r->left + (width - w) / 2; else if (fmt & 2) x = r->right - w;
		}
		PetDrawTextRaw(&copy, x, y, t.data(), (int)t.size(), dc->textColor, dc->bkMode == 2);
		if (ul >= 0 && ul < (int)t.size())
		{
			int ux = x + PetTextWidthRaw(f, t.data(), ul), uw = PetTextWidthRaw(f, t.data() + ul, 1);
			PetDC c2 = copy; PetFill(&c2, ux, y + asc + 1, uw, 1, dc->textColor);
		}
		y += hg;
	}
	return total;
}
int EnumFontFamilies(HDC, LPCSTR, FONTENUMPROC, LPARAM) { return 0; }

// ---------------------------------------------------------------------------------------------------------------------- pictures
// the copy of a picture into a target; keyed: the pixels with alpha 0 are not copied
void PetBlend(PetTarget t, int x, int y, const PetBitmap* src, int sx, int sy, int w, int hh, const RECT& clip, bool keyed)
{
	for (int j = 0; j < hh; j++)
	{
		int dy = y + j, syy = sy + j;
		if (dy < clip.top || dy >= clip.bottom || dy < 0 || dy >= t.h || syy < 0 || syy >= src->h) continue;
		for (int i = 0; i < w; i++)
		{
			int dx = x + i, sxx = sx + i;
			if (dx < clip.left || dx >= clip.right || dx < 0 || dx >= t.w || sxx < 0 || sxx >= src->w) continue;
			uint32_t c = src->px[(size_t)syy * src->w + sxx];
			if (keyed && !(c >> 24)) continue;
			t.px[(size_t)dy * t.w + dx] = c | 0xff000000u;
		}
	}
}

BOOL BitBlt(HDC dh, int x, int y, int w, int hh, HDC sh, int sx, int sy, DWORD rop)
{
	PetDC* dst = (PetDC*)dh; PetDC* src = (PetDC*)sh;
	PetTarget t = TargetOf(dst);
	if (!t.px) return FALSE;
	if (rop == 0x00000042) { PetFill(dst, x, y, w, hh, 0); return TRUE; }
	if (rop == 0x00FF0062) { PetFill(dst, x, y, w, hh, 0xffffff); return TRUE; }
	if (rop == 0x00F00021) { RECT r = { x, y, x + w, y + hh }; FillWithBrush(dst, r, dst->brush); return TRUE; }
	if (!src) return FALSE;
	PetTarget s = TargetOf(src);
	if (!s.px) return FALSE;
	bool invert = (rop == 0x00330008), xorop = (rop == 0x00660046), andop = (rop == 0x008800C6), orop = (rop == 0x00EE0086);
	std::vector<uint32_t> tmp((size_t)w * hh);
	for (int j = 0; j < hh; j++) for (int i = 0; i < w; i++)
	{
		int px = sx + i + src->ox, py = sy + j + src->oy;
		tmp[(size_t)j * w + i] = (px >= 0 && py >= 0 && px < s.w && py < s.h) ? s.px[(size_t)py * s.w + px] : 0xff000000u;
	}
	for (int j = 0; j < hh; j++) for (int i = 0; i < w; i++)
	{
		int px = x + i + dst->ox, py = y + j + dst->oy;
		if (px < 0 || py < 0 || px >= t.w || py >= t.h || !InClip(dst, px, py)) continue;
		uint32_t c = tmp[(size_t)j * w + i], &d = t.px[(size_t)py * t.w + px];
		if (invert) d = (~c) | 0xff000000u; else if (xorop) d ^= (c & 0x00ffffffu); else if (andop) d &= c; else if (orop) d |= c; else d = c | 0xff000000u;
	}
	return TRUE;
}

int StretchDIBits(HDC h, int xd, int yd, int wd, int hd, int xs, int ys, int ws, int hs, const void* bits, const BITMAPINFO* bi, UINT usage, DWORD rop)
{
	PetDC* dc = (PetDC*)h; PetTarget t = TargetOf(dc);
	if (!t.px) return 0;
	PetBitmap* b = PetBitmapFromDIB(bi, bits, usage);
	int bh = bi->bmiHeader.biHeight < 0 ? -bi->bmiHeader.biHeight : bi->bmiHeader.biHeight;
	bool topdown = bi->bmiHeader.biHeight < 0;
	// ys counts from the bottom of a bottom-up bitmap
	int sy0 = topdown ? ys : bh - ys - hs;
	if (wd < 0) wd = ws; if (hd < 0) hd = hs;
	for (int j = 0; j < (hd < 0 ? -hd : hd); j++)
		for (int i = 0; i < (wd < 0 ? -wd : wd); i++)
		{
			int sx = xs + (int)((long long)i * ws / (wd ? (wd < 0 ? -wd : wd) : 1)), sy = sy0 + (int)((long long)j * hs / (hd ? (hd < 0 ? -hd : hd) : 1));
			if (sx < 0 || sy < 0 || sx >= b->w || sy >= b->h) continue;
			int px = xd + i + dc->ox, py = yd + j + dc->oy;
			if (px < 0 || py < 0 || px >= t.w || py >= t.h || !InClip(dc, px, py)) continue;
			t.px[(size_t)py * t.w + px] = b->px[(size_t)sy * b->w + sx] | 0xff000000u;
		}
	delete b;
	return hd;
}
HBITMAP CreateDIBitmap(HDC, const BITMAPINFOHEADER* hdr, DWORD init, const void* bits, const BITMAPINFO* bi, UINT usage)
{
	if (init & 4 && bits && bi) return (HBITMAP)PetBitmapFromDIB(bi, bits, usage);		// CBM_INIT
	PetBitmap* b = new PetBitmap(hdr->biWidth, hdr->biHeight < 0 ? -hdr->biHeight : hdr->biHeight, hdr->biBitCount);
	return (HBITMAP)b;
}
int GetDIBits(HDC h, HBITMAP hb, UINT start, UINT lines, LPVOID bits, LPBITMAPINFO bi, UINT usage)
{
	PetBitmap* b = As<PetBitmap>(hb, GDI_BITMAP);
	if (!b) return 0;
	BITMAPINFOHEADER& hd = bi->bmiHeader;
	if (!bits)		// the description is asked
	{
		hd.biWidth = b->w; hd.biHeight = b->h; hd.biPlanes = 1; if (!hd.biBitCount) hd.biBitCount = 32; hd.biCompression = BI_RGB;
		return b->h;
	}
	int w = b->w, stride = ((w * hd.biBitCount + 31) / 32) * 4;
	bool topdown = hd.biHeight < 0;
	for (UINT l = 0; l < lines && start + l < (UINT)b->h; l++)
	{
		int sy = topdown ? (int)(start + l) : b->h - 1 - (int)(start + l);
		BYTE* row = (BYTE*)bits + (size_t)l * stride;
		for (int x = 0; x < w; x++)
		{
			uint32_t c = b->px[(size_t)sy * w + x];
			BYTE r = (c >> 16) & 255, g = (c >> 8) & 255, bl = c & 255;
			if (hd.biBitCount == 32) { row[x * 4] = bl; row[x * 4 + 1] = g; row[x * 4 + 2] = r; row[x * 4 + 3] = 0; }
			else if (hd.biBitCount == 24) { row[x * 3] = bl; row[x * 3 + 1] = g; row[x * 3 + 2] = r; }
			else if (hd.biBitCount == 8)
			{
				int best = 0, bd = 1 << 30; int n = hd.biClrUsed ? (int)hd.biClrUsed : 256;
				for (int i = 0; i < n; i++) { int dr = bi->bmiColors[i].rgbRed - r, dg = bi->bmiColors[i].rgbGreen - g, db = bi->bmiColors[i].rgbBlue - bl; int d = dr * dr + dg * dg + db * db; if (d < bd) { bd = d; best = i; if (!d) break; } }
				row[x] = (BYTE)best;
			}
		}
	}
	return lines;
}
