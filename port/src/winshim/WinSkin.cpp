// The skin of the shim: the palette and the shapes of the Material look (see WinSkin.h).
#include "WinSkin.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace
{
	int Kind = -1;

#define RGBX(r, g, b) ((COLORREF)((r) | ((g) << 8) | ((b) << 16)))

	// the Material 3 scheme (green); the same colors as the application around the editor on Android
	const COLORREF Dark[SK_COUNT] =
	{
		RGBX(0x1a, 0x1c, 0x17),		// surface
		RGBX(0x1e, 0x20, 0x1b),		// low
		RGBX(0x23, 0x25, 0x20),		// container
		RGBX(0x2d, 0x2f, 0x2a),		// high
		RGBX(0x38, 0x3a, 0x34),		// highest
		RGBX(0xe2, 0xe3, 0xda),		// on surface
		RGBX(0xc3, 0xc8, 0xba),		// on surface variant
		RGBX(0x8d, 0x92, 0x86),		// outline
		RGBX(0x43, 0x48, 0x3f),		// outline variant
		RGBX(0x9c, 0xd7, 0x7d),		// primary
		RGBX(0x0f, 0x39, 0x00),		// on primary
		RGBX(0x23, 0x51, 0x08),		// primary container
		RGBX(0xb7, 0xf3, 0x97),		// on primary container
		RGBX(0x3e, 0x4a, 0x36),		// secondary container
		RGBX(0xd9, 0xe7, 0xcd),		// on secondary container
		RGBX(0xd8, 0xdc, 0xd0),		// the tile under the pictures
		RGBX(0x00, 0x00, 0x00)
	};
	const COLORREF Light[SK_COUNT] =
	{
		RGBX(0xfd, 0xfd, 0xf5),
		RGBX(0xf7, 0xf8, 0xef),
		RGBX(0xf1, 0xf2, 0xe9),
		RGBX(0xec, 0xed, 0xe3),
		RGBX(0xe6, 0xe7, 0xde),
		RGBX(0x1a, 0x1c, 0x17),
		RGBX(0x43, 0x48, 0x3f),
		RGBX(0x73, 0x79, 0x6e),
		RGBX(0xc3, 0xc8, 0xba),
		RGBX(0x3b, 0x6a, 0x20),
		RGBX(0xff, 0xff, 0xff),
		RGBX(0xb7, 0xf3, 0x97),
		RGBX(0x0a, 0x21, 0x00),
		RGBX(0xd9, 0xe7, 0xcd),
		RGBX(0x13, 0x1f, 0x0d),
		RGBX(0xf1, 0xf2, 0xe9),
		RGBX(0x00, 0x00, 0x00)
	};

	// a pixel of the shape: the coverage of the rounded box (the signed distance to its edge)
	inline float BoxCov(float px, float py, float x, float y, float w, float h, float r)
	{
		float cx = x + w * 0.5f, cy = y + h * 0.5f;
		float qx = fabsf(px - cx) - (w * 0.5f - r), qy = fabsf(py - cy) - (h * 0.5f - r);
		float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
		float inner = qx > qy ? qx : qy;
		float d = sqrtf(ox * ox + oy * oy) + (inner < 0 ? inner : 0) - r;
		float c = 0.5f - d;
		return c < 0 ? 0 : c > 1 ? 1 : c;
	}
	inline unsigned A(float cov, unsigned alpha) { return (unsigned)(cov * alpha + 0.5f); }
}

int PetSkinKindNow()
{
	if (Kind < 0)
	{
		const char* s = getenv("PETER_ED_SKIN");
		Kind = PETSKIN_DARK;
		if (s && *s)
		{
			if (!strcmp(s, "classic") || !strcmp(s, "win95") || !strcmp(s, "0")) Kind = PETSKIN_CLASSIC;
			else if (!strcmp(s, "material-light") || !strcmp(s, "light")) Kind = PETSKIN_LIGHT;
		}
	}
	return Kind;
}

COLORREF PetSkinColor(int role)
{
	if (role < 0 || role >= SK_COUNT) role = 0;
	return PetSkinKindNow() == PETSKIN_LIGHT ? Light[role] : Dark[role];
}

// the table of GetSysColor of Windows (COLOR_SCROLLBAR = 0 ...) for the Material look
bool PetSkinSysColor(int i, DWORD* out)
{
	if (!PetSkinOn()) return false;
	static const int map[25] =
	{
		SK_HIGH,			//  0 scroll bar
		SK_SURFACE,			//  1 desktop
		SK_PRIMCONT,		//  2 active caption
		SK_HIGH,			//  3 inactive caption
		SK_LOW,				//  4 menu
		SK_SURFACE,			//  5 window
		SK_OUTLINEVAR,		//  6 window frame
		SK_ON,				//  7 menu text
		SK_ON,				//  8 window text
		SK_ONPRIMCONT,		//  9 caption text
		SK_CONTAINER,		// 10 active border
		SK_CONTAINER,		// 11 inactive border
		SK_SURFACE,			// 12 workspace
		SK_SECCONT,			// 13 highlight
		SK_ONSECCONT,		// 14 highlight text
		SK_CONTAINER,		// 15 button face
		SK_OUTLINEVAR,		// 16 button shadow
		SK_OUTLINE,			// 17 gray text
		SK_ON,				// 18 button text
		SK_ONVAR,			// 19 inactive caption text
		SK_HIGHEST,			// 20 3D highlight
		SK_SURFACE,			// 21 3D dark shadow
		SK_HIGH,			// 22 3D light
		SK_ON,				// 23 info text
		SK_HIGHEST			// 24 info background
	};
	if (i < 0 || i > 24) return false;
	*out = PetSkinColor(map[i]);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------- shapes

void PetRoundFill(PetDC* dc, int x, int y, int w, int h, int r, COLORREF color, unsigned alpha)
{
	if (w <= 0 || h <= 0 || alpha == 0) return;
	if (r * 2 > w) r = w / 2;
	if (r * 2 > h) r = h / 2;
	if (r < 0) r = 0;
	if (alpha == 255)
	{
		if (r == 0) { PetFill(dc, x, y, w, h, color); return; }
		PetFill(dc, x + r, y, w - 2 * r, h, color);					// the middle
		PetFill(dc, x, y + r, r, h - 2 * r, color);					// the sides
		PetFill(dc, x + w - r, y + r, r, h - 2 * r, color);
		for (int k = 0; k < 4; k++)									// the corners
		{
			int ox = (k & 1) ? x + w - r : x, oy = (k & 2) ? y + h - r : y;
			for (int yy = 0; yy < r; yy++)
				for (int xx = 0; xx < r; xx++)
				{
					float c = BoxCov(ox + xx + 0.5f, oy + yy + 0.5f, (float)x, (float)y, (float)w, (float)h, (float)r);
					if (c >= 0.999f) PetFill(dc, ox + xx, oy + yy, 1, 1, color);
					else if (c > 0) PetBlendPixel(dc, ox + xx, oy + yy, color, A(c, 255));
				}
		}
		return;
	}
	for (int yy = 0; yy < h; yy++)
		for (int xx = 0; xx < w; xx++)
		{
			bool corner = (xx < r || xx >= w - r) && (yy < r || yy >= h - r);
			float c = corner ? BoxCov(x + xx + 0.5f, y + yy + 0.5f, (float)x, (float)y, (float)w, (float)h, (float)r) : 1.0f;
			if (c > 0) PetBlendPixel(dc, x + xx, y + yy, color, A(c, alpha));
		}
}

static void Solid(PetDC* dc, int x, int y, int w, int h, COLORREF color, unsigned alpha)
{
	if (w <= 0 || h <= 0) return;
	if (alpha == 255) { PetFill(dc, x, y, w, h, color); return; }
	for (int yy = 0; yy < h; yy++) for (int xx = 0; xx < w; xx++) PetBlendPixel(dc, x + xx, y + yy, color, alpha);
}

void PetRoundFrame(PetDC* dc, int x, int y, int w, int h, int r, int t, COLORREF color, unsigned alpha)
{
	if (w <= 0 || h <= 0 || t <= 0) return;
	if (r * 2 > w) r = w / 2;
	if (r * 2 > h) r = h / 2;
	if (r < 0) r = 0;
	if (r == 0)
	{
		Solid(dc, x, y, w, t, color, alpha); Solid(dc, x, y + h - t, w, t, color, alpha);
		Solid(dc, x, y + t, t, h - 2 * t, color, alpha); Solid(dc, x + w - t, y + t, t, h - 2 * t, color, alpha);
		return;
	}
	float ir = (float)(r > t ? r - t : 0);
	for (int yy = 0; yy < h; yy++)
	{
		bool full = yy < t || yy >= h - t, corner = yy < r || yy >= h - r;
		if (!full && !corner) { Solid(dc, x, y + yy, t, 1, color, alpha); Solid(dc, x + w - t, y + yy, t, 1, color, alpha); continue; }
		int xl = r, xr = w - r;
		for (int xx = 0; xx < w; xx++)
		{
			if (xx >= xl && xx < xr) { xx = xr - 1; continue; }
			float co = BoxCov(x + xx + 0.5f, y + yy + 0.5f, (float)x, (float)y, (float)w, (float)h, (float)r);
			float ci = BoxCov(x + xx + 0.5f, y + yy + 0.5f, (float)(x + t), (float)(y + t), (float)(w - 2 * t), (float)(h - 2 * t), ir);
			float c = co - ci;
			if (c > 0.002f) PetBlendPixel(dc, x + xx, y + yy, color, A(c, alpha));
		}
		if (full) Solid(dc, x + xl, y + yy, xr - xl, 1, color, alpha);
	}
}

void PetDisc(PetDC* dc, int cx2, int cy2, int r2, COLORREF color, unsigned alpha)
{
	float cx = cx2 * 0.5f, cy = cy2 * 0.5f, r = r2 * 0.5f;
	int x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1), y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
	for (int y = y0; y <= y1; y++)
		for (int x = x0; x <= x1; x++)
		{
			float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
			float c = r + 0.5f - sqrtf(dx * dx + dy * dy);
			c = c < 0 ? 0 : c > 1 ? 1 : c;
			if (c > 0) PetBlendPixel(dc, x, y, color, A(c, alpha));
		}
}

void PetRing(PetDC* dc, int cx2, int cy2, int r2, int t, COLORREF color, unsigned alpha)
{
	float cx = cx2 * 0.5f, cy = cy2 * 0.5f, r = r2 * 0.5f;
	int x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1), y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
	for (int y = y0; y <= y1; y++)
		for (int x = x0; x <= x1; x++)
		{
			float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
			float d = sqrtf(dx * dx + dy * dy);
			float co = r + 0.5f - d, ci = r - t + 0.5f - d;
			co = co < 0 ? 0 : co > 1 ? 1 : co; ci = ci < 0 ? 0 : ci > 1 ? 1 : ci;
			float c = co - ci;
			if (c > 0.002f) PetBlendPixel(dc, x, y, color, A(c, alpha));
		}
}

void PetLineAA(PetDC* dc, float x0, float y0, float x1, float y1, float thick, COLORREF color, unsigned alpha)
{
	float minx = x0 < x1 ? x0 : x1, maxx = x0 < x1 ? x1 : x0, miny = y0 < y1 ? y0 : y1, maxy = y0 < y1 ? y1 : y0;
	float hw = thick * 0.5f;
	float vx = x1 - x0, vy = y1 - y0, len2 = vx * vx + vy * vy;
	for (int y = (int)floorf(miny - hw - 1); y <= (int)ceilf(maxy + hw + 1); y++)
		for (int x = (int)floorf(minx - hw - 1); x <= (int)ceilf(maxx + hw + 1); x++)
		{
			float px = x + 0.5f - x0, py = y + 0.5f - y0;
			float t = len2 > 0 ? (px * vx + py * vy) / len2 : 0;
			t = t < 0 ? 0 : t > 1 ? 1 : t;
			float dx = px - t * vx, dy = py - t * vy;
			float c = hw + 0.5f - sqrtf(dx * dx + dy * dy);
			c = c < 0 ? 0 : c > 1 ? 1 : c;
			if (c > 0) PetBlendPixel(dc, x, y, color, A(c, alpha));
		}
}

void PetChevron(PetDC* dc, int cx, int cy, int s, int dir, COLORREF color)
{
	float h = s * 0.5f, f = (float)s * 0.5f;
	float t = s >= 12 ? 1.8f : 1.5f;
	switch (dir)
	{
	case 0: PetLineAA(dc, cx - f, cy + h * 0.5f, (float)cx, cy - h * 0.5f, t, color); PetLineAA(dc, (float)cx, cy - h * 0.5f, cx + f, cy + h * 0.5f, t, color); break;
	case 1: PetLineAA(dc, cx - f, cy - h * 0.5f, (float)cx, cy + h * 0.5f, t, color); PetLineAA(dc, (float)cx, cy + h * 0.5f, cx + f, cy - h * 0.5f, t, color); break;
	case 2: PetLineAA(dc, cx + h * 0.5f, cy - f, cx - h * 0.5f, (float)cy, t, color); PetLineAA(dc, cx - h * 0.5f, (float)cy, cx + h * 0.5f, cy + f, t, color); break;
	default: PetLineAA(dc, cx - h * 0.5f, cy - f, cx + h * 0.5f, (float)cy, t, color); PetLineAA(dc, cx + h * 0.5f, (float)cy, cx - h * 0.5f, cy + f, t, color); break;
	}
}

void PetTick(PetDC* dc, int x, int y, int s, COLORREF color)
{
	float t = s >= 12 ? 2.0f : 1.6f;
	PetLineAA(dc, x + s * 0.22f, y + s * 0.52f, x + s * 0.42f, y + s * 0.72f, t, color);
	PetLineAA(dc, x + s * 0.42f, y + s * 0.72f, x + s * 0.78f, y + s * 0.30f, t, color);
}
