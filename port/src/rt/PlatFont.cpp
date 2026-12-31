// Text rendering: the built-in fonts (the font files are embedded with .incbin) and stb_truetype.
#include "Main.h"
#include "Font.h"
#include <map>
#include <vector>
#include <math.h>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../../third_party/stb_truetype.h"

#ifndef PET_FONT_DIR
#define PET_FONT_DIR "fonts"
#endif

// (the assembler of Windows (COFF) has no .previous, and the names of C have an underscore in front of them on 32 bit Windows)
#if defined(_WIN32) && defined(__i386__)
#define PET_SYM(s) "_" #s
#else
#define PET_SYM(s) #s
#endif
#ifdef _WIN32
#define PET_SECTION ".section .rdata,\"dr\"\n"
#define PET_PREV ".text\n"
#else
#define PET_SECTION ".section .rodata\n"
#define PET_PREV ".previous\n"
#endif
#define INCBIN(sym, file) \
	__asm__(PET_SECTION ".balign 16\n.global " PET_SYM(sym) "\n" PET_SYM(sym) ":\n.incbin \"" PET_FONT_DIR "/" file "\"\n.global " PET_SYM(sym##_end) "\n" PET_SYM(sym##_end) ":\n.byte 0\n" PET_PREV); \
	extern "C" const unsigned char sym[]

INCBIN(petfont_sans_r, "LiberationSans-Regular.ttf");
INCBIN(petfont_sans_b, "LiberationSans-Bold.ttf");
INCBIN(petfont_sans_i, "LiberationSans-Italic.ttf");
INCBIN(petfont_sans_bi, "LiberationSans-BoldItalic.ttf");
INCBIN(petfont_serif_r, "LiberationSerif-Regular.ttf");
INCBIN(petfont_serif_b, "LiberationSerif-Bold.ttf");
INCBIN(petfont_serif_i, "LiberationSerif-Italic.ttf");
INCBIN(petfont_serif_bi, "LiberationSerif-BoldItalic.ttf");
INCBIN(petfont_mono_r, "LiberationMono-Regular.ttf");
INCBIN(petfont_mono_b, "LiberationMono-Bold.ttf");
INCBIN(petfont_mono_i, "LiberationMono-Italic.ttf");
INCBIN(petfont_mono_bi, "LiberationMono-BoldItalic.ttf");
INCBIN(petfont_rb_r, "Roboto-Regular.ttf");
INCBIN(petfont_rb_b, "Roboto-Medium.ttf");
INCBIN(petfont_rb_i, "Roboto-Italic.ttf");
INCBIN(petfont_rb_bi, "Roboto-MediumItalic.ttf");

namespace
{
	const unsigned char* FontData[12] =
	{
		petfont_sans_r, petfont_sans_b, petfont_sans_i, petfont_sans_bi,
		petfont_serif_r, petfont_serif_b, petfont_serif_i, petfont_serif_bi,
		petfont_mono_r, petfont_mono_b, petfont_mono_i, petfont_mono_bi
	};

	// the Material skin of the controls (Widget.cpp) has Roboto instead of the sans serif face (the serif and the fixed pitch faces stay)
	const unsigned char* RobotoData[4] = { petfont_rb_r, petfont_rb_b, petfont_rb_i, petfont_rb_bi };
	bool			UseRoboto = false;

	stbtt_fontinfo	Faces[12];
	bool			FaceOk[12];
	bool			FaceTried[12];

	int FaceIndex(int flags)
	{
		int family = (flags & PLAT_FONT_MONO) ? 2 : ((flags & PLAT_FONT_SERIF) ? 1 : 0);
		return family * 4 + ((flags & PLAT_FONT_BOLD) ? 1 : 0) + ((flags & PLAT_FONT_ITALIC) ? 2 : 0);
	}

	stbtt_fontinfo* Face(int flags)
	{
		int i = FaceIndex(flags);
		if (!FaceTried[i])
		{
			FaceTried[i] = true;
			const unsigned char* data = (UseRoboto && i < 4) ? RobotoData[i] : FontData[i];
			FaceOk[i] = stbtt_InitFont(&Faces[i], data, stbtt_GetFontOffsetForIndex(data, 0)) != 0;
		}
		return FaceOk[i] ? &Faces[i] : NULL;
	}

	struct Glyph
	{
		int		Advance;			// in pixels (rounded)
		int		X0, Y0, W, H;		// the bitmap relative to the pen at the baseline
		std::vector<BYTE> Alpha;
	};

	struct GlyphKey
	{
		int		Face, Code, Height, Width;
		bool operator<(const GlyphKey& o) const
		{
			if (Face != o.Face) return Face < o.Face;
			if (Code != o.Code) return Code < o.Code;
			if (Height != o.Height) return Height < o.Height;
			return Width < o.Width;
		}
	};

	std::map<GlyphKey, Glyph> Cache;

	float Scale(stbtt_fontinfo* f, int height) { return stbtt_ScaleForPixelHeight(f, (float)height); }

	const Glyph& GetGlyph(int flags, int code, int height, double width)
	{
		GlyphKey key;
		key.Face = FaceIndex(flags);
		key.Code = code;
		key.Height = height;
		key.Width = (int)floor(width * 1000 + 0.5);
		std::map<GlyphKey, Glyph>::iterator it = Cache.find(key);
		if (it != Cache.end()) return it->second;

		Glyph g;
		g.Advance = 0; g.X0 = g.Y0 = g.W = g.H = 0;
		stbtt_fontinfo* f = Face(flags);
		if (f)
		{
			float sy = Scale(f, height);
			float sx = sy * (float)width;
			int adv = 0, lsb = 0;
			stbtt_GetCodepointHMetrics(f, code, &adv, &lsb);
			g.Advance = (int)floor(adv * sx + 0.5f);
			int x0, y0, x1, y1;
			stbtt_GetCodepointBitmapBox(f, code, sx, sy, &x0, &y0, &x1, &y1);
			g.X0 = x0; g.Y0 = y0; g.W = x1 - x0; g.H = y1 - y0;
			if (g.W > 0 && g.H > 0)
			{
				g.Alpha.resize((size_t)g.W * g.H);
				stbtt_MakeCodepointBitmap(f, &g.Alpha[0], g.W, g.H, g.W, sx, sy, code);
			}
		}
		if (Cache.size() > 20000) Cache.clear();
		return Cache.insert(std::make_pair(key, g)).first->second;
	}

	double RelWidth(double width) { width = fabs(width); return (width <= 0.0001) ? 1.0 : width; }
}

void PlatFontMaterial(bool on)
{
	if (on == UseRoboto) return;
	UseRoboto = on;
	for (int i = 0; i < 4; i++) FaceTried[i] = false;
	Cache.clear();
}

int FontCellHeight(int height)
{
	if (height < 0) height = -height;
	return (height == 0) ? 16 : height;
}

int FontAscent(int height, int flags)
{
	height = FontCellHeight(height);
	stbtt_fontinfo* f = Face(flags);
	if (!f) return height * 4 / 5;
	int a, d, g;
	stbtt_GetFontVMetrics(f, &a, &d, &g);
	return (int)floor(a * Scale(f, height) + 0.5f);
}

int FontTextWidth(const WCHAR* text, int len, int height, double width, int flags)
{
	height = FontCellHeight(height);
	width = RelWidth(width);
	int w = 0;
	for (int i = 0; i < len; i++)
	{
		int c = text[i];
		if (c < 32) continue;
		if (c >= 0xd800 && c < 0xdc00 && i + 1 < len) { c = 0x10000 + ((c - 0xd800) << 10) + (text[i + 1] - 0xdc00); i++; }
		w += GetGlyph(flags, c, height, width).Advance;
	}
	return w;
}

bool FontRender(const WCHAR* text, int len, int height, double width, int flags, TextBitmap* bmp)
{
	height = FontCellHeight(height);
	width = RelWidth(width);
	bmp->Width = FontTextWidth(text, len, height, width, flags);
	bmp->Height = height;
	bmp->Ascent = FontAscent(height, flags);
	bmp->Alpha = NULL;
	if (bmp->Width <= 0) return false;

	bmp->Alpha = (BYTE*)calloc((size_t)bmp->Width * height, 1);
	if (!bmp->Alpha) return false;

	int pen = 0;
	for (int i = 0; i < len; i++)
	{
		int c = text[i];
		if (c < 32) continue;
		if (c >= 0xd800 && c < 0xdc00 && i + 1 < len) { c = 0x10000 + ((c - 0xd800) << 10) + (text[i + 1] - 0xdc00); i++; }
		const Glyph& g = GetGlyph(flags, c, height, width);
		for (int y = 0; y < g.H; y++)
		{
			int py = bmp->Ascent + g.Y0 + y;
			if (py < 0 || py >= height) continue;
			for (int x = 0; x < g.W; x++)
			{
				int px = pen + g.X0 + x;
				if (px < 0 || px >= bmp->Width) continue;
				BYTE a = g.Alpha[(size_t)y * g.W + x];
				BYTE* d = bmp->Alpha + (size_t)py * bmp->Width + px;
				if (a > *d) *d = a;
			}
		}
		pen += g.Advance;
	}

// underline and strikeout
	int thick = height / 14;
	if (thick < 1) thick = 1;
	if (flags & PLAT_FONT_UNDERLINE)
	{
		int y0 = bmp->Ascent + (height - bmp->Ascent) / 3 + 1;
		for (int t = 0; t < thick; t++)
			if (y0 + t >= 0 && y0 + t < height) memset(bmp->Alpha + (size_t)(y0 + t) * bmp->Width, 255, bmp->Width);
	}
	if (flags & PLAT_FONT_STRIKEOUT)
	{
		int y0 = bmp->Ascent - bmp->Ascent * 3 / 10;
		for (int t = 0; t < thick; t++)
			if (y0 + t >= 0 && y0 + t < height) memset(bmp->Alpha + (size_t)(y0 + t) * bmp->Width, 255, bmp->Width);
	}
	return true;
}

void FontFree(TextBitmap* bmp)
{
	free(bmp->Alpha);
	bmp->Alpha = NULL;
}

static int ToWide(const char* text, int len, std::vector<WCHAR>& w)
{
	if (len < 0) len = (int)strlen(text);
	w.resize(len + 2);
	int n = PlatMultiToWide(CodePage ? (int)CodePage : PlatCodePage(), text, len, &w[0], len + 1);
	if (n < 0) n = 0;
	return n;
}

int FontMeasure(const char* text, int len, int height, double width, int flags)
{
	std::vector<WCHAR> w;
	int n = ToWide(text, len, w);
	return FontTextWidth(&w[0], n, height, width, flags);
}

int FontDraw(DWORD* dst, int dstWidth, int dstHeight, int x, int y, const char* text, int len, int height, double width,
	int flags, DWORD color, int clipLeft, int clipTop, int clipRight, int clipBottom)
{
	std::vector<WCHAR> w;
	int n = ToWide(text, len, w);
	TextBitmap bmp;
	if (!FontRender(&w[0], n, height, width, flags, &bmp)) return bmp.Width;

	if (clipLeft < 0) clipLeft = 0;
	if (clipTop < 0) clipTop = 0;
	if (clipRight > dstWidth) clipRight = dstWidth;
	if (clipBottom > dstHeight) clipBottom = dstHeight;

	int cr = (color >> 16) & 255, cg = (color >> 8) & 255, cb = color & 255;
	for (int j = 0; j < bmp.Height; j++)
	{
		int py = y + j;
		if (py < clipTop || py >= clipBottom) continue;
		DWORD* row = dst + (size_t)py * dstWidth;
		for (int i = 0; i < bmp.Width; i++)
		{
			int px = x + i;
			if (px < clipLeft || px >= clipRight) continue;
			int a = bmp.Alpha[(size_t)j * bmp.Width + i];
			if (!a) continue;
			DWORD d = row[px];
			int dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255;
			dr += (cr - dr) * a / 255; dg += (cg - dg) * a / 255; db += (cb - db) * a / 255;
			row[px] = ((DWORD)dr << 16) | ((DWORD)dg << 8) | (DWORD)db;
		}
	}
	int res = bmp.Width;
	FontFree(&bmp);
	return res;
}

// ---------------------------------------------------------------------------------------------------------------------
// the text of a program into a 1 bit mask (rows from the bottom, 0 = text, the left pixel is bit 7)

void PlatTextMask(const char* text, int x, int y, int height, double width, double angle, int flags, BYTE* mask, int maskWidth, int maskHeight)
{
	std::vector<WCHAR> w;
	int n = ToWide(text, -1, w);
	if (n <= 0) return;

	TextBitmap bmp;
	if (!FontRender(&w[0], n, height, width, flags, &bmp)) return;

	int widthbyte = ((maskWidth + 15) & ~0xf) / 8;
	double c = cos(angle), s = sin(angle);

	if (fabs(angle) < 1e-9)
	{
		for (int j = 0; j < bmp.Height; j++)
		{
			int py = y + j;
			if (py < 0 || py >= maskHeight) continue;
			BYTE* row = mask + (size_t)(maskHeight - 1 - py) * widthbyte;
			for (int i = 0; i < bmp.Width; i++)
			{
				int px = x + i;
				if (px < 0 || px >= maskWidth) continue;
				if (bmp.Alpha[(size_t)j * bmp.Width + i] >= 100) row[px >> 3] &= (BYTE)~(0x80 >> (px & 7));
			}
		}
	}
	else
	{
// the cell turned counter-clockwise around its top left corner (x, y): inverse mapping of the pixels of the mask
		double ex[4] = { 0, (double)bmp.Width, 0, (double)bmp.Width };
		double ey[4] = { 0, 0, (double)bmp.Height, (double)bmp.Height };
		double minx = 1e9, maxx = -1e9, miny = 1e9, maxy = -1e9;
		for (int k = 0; k < 4; k++)
		{
			double px = x + ex[k] * c + ey[k] * s;
			double py = y - ex[k] * s + ey[k] * c;
			if (px < minx) minx = px;
			if (px > maxx) maxx = px;
			if (py < miny) miny = py;
			if (py > maxy) maxy = py;
		}
		int x0 = (int)floor(minx), x1 = (int)ceil(maxx), y0 = (int)floor(miny), y1 = (int)ceil(maxy);
		if (x0 < 0) x0 = 0;
		if (y0 < 0) y0 = 0;
		if (x1 > maskWidth) x1 = maskWidth;
		if (y1 > maskHeight) y1 = maskHeight;
		for (int py = y0; py < y1; py++)
		{
			BYTE* row = mask + (size_t)(maskHeight - 1 - py) * widthbyte;
			for (int px = x0; px < x1; px++)
			{
				double dx = px + 0.5 - x, dy = py + 0.5 - y;
				double u = dx * c - dy * s;
				double v = dx * s + dy * c;
				int iu = (int)floor(u), iv = (int)floor(v);
				if (iu < 0 || iu >= bmp.Width || iv < 0 || iv >= bmp.Height) continue;
				if (bmp.Alpha[(size_t)iv * bmp.Width + iu] >= 100) row[px >> 3] &= (BYTE)~(0x80 >> (px & 7));
			}
		}
	}
	FontFree(&bmp);
}

int PlatTextWidth(const char* text, int height, double width, int flags)
{
	return FontMeasure(text, -1, height, width, flags);
}
