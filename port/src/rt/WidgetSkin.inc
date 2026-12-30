// The skin of the controls, the part that needs nothing else of Widget.cpp (it is included into the unnamed namespace there):
// the state (which skin, which colors), the anti-aliased shapes the Material skin draws with, and the mapping of the colors
// the programs ask for.  The skin changes only the look; the places and sizes of the controls are the ones of the program.
//
//   WG_SKIN_CLASSIC   the look of the original (Windows 2000), exactly as before
//   WG_SKIN_MATERIAL  Material 3: rounded shapes, tonal buttons, outlined fields, the colors of the theme the platform gives
//
// The colors the program chose itself are never changed; only the system colors (the gray of a window, the white of a field,
// the black of a text) are replaced by the ones of the theme.

WidgetTheme MakeTheme(bool dark)
{
	WidgetTheme t;
	memset(&t, 0, sizeof(t));
	t.dark = dark;
	if (!dark)
	{
		t.primary = 0x386A20; t.onPrimary = 0xFFFFFF; t.primaryContainer = 0xB7F397; t.onPrimaryContainer = 0x042100;
		t.secondaryContainer = 0xD9E7CB; t.onSecondaryContainer = 0x131F0D;
		t.surface = 0xFDFDF5; t.onSurface = 0x1A1C18; t.onSurfaceVariant = 0x43483E; t.outline = 0x74796D; t.outlineVariant = 0xC3C8BB;
		t.container = 0xF1F2E9; t.containerHigh = 0xEBEDE3; t.containerHighest = 0xE6E9DE; t.error = 0xBA1A1A;
	}
	else
	{
		t.primary = 0x9CD67D; t.onPrimary = 0x0B3900; t.primaryContainer = 0x205107; t.onPrimaryContainer = 0xB7F397;
		t.secondaryContainer = 0x3E4A36; t.onSecondaryContainer = 0xD9E7CB;
		t.surface = 0x1A1C18; t.onSurface = 0xE2E3DB; t.onSurfaceVariant = 0xC3C8BB; t.outline = 0x8D9286; t.outlineVariant = 0x43483E;
		t.container = 0x222520; t.containerHigh = 0x2C2F2A; t.containerHighest = 0x373A34; t.error = 0xFFB4AB;
	}
	return t;
}

WidgetTheme TH = MakeTheme(false);
int			SkinMode = WG_SKIN_CLASSIC;
bool		SkinSwitches = false;				// check boxes are drawn as switches
bool		SkinSet = false;					// the platform has chosen (otherwise the environment variable PETER_SKIN is read)

bool Material() { return SkinMode == WG_SKIN_MATERIAL; }

// a color mixed from a and b (t = 0..255 is the part of b)
DWORD MixCol(DWORD a, DWORD b, int t)
{
	int r = (int)(((a >> 16) & 255) * (255 - t) + ((b >> 16) & 255) * t + 127) / 255;
	int g = (int)(((a >> 8) & 255) * (255 - t) + ((b >> 8) & 255) * t + 127) / 255;
	int bl = (int)((a & 255) * (255 - t) + (b & 255) * t + 127) / 255;
	return ((DWORD)r << 16) | ((DWORD)g << 8) | (DWORD)bl;
}

DWORD StateLayer(DWORD base, DWORD content) { return MixCol(base, content, 31); }		// pressed: 12 % of the content color
DWORD Dim(DWORD fg) { return MixCol(TH.surface, fg, 97); }									// disabled: 38 %

// a pixel covered by a (0..255) of the color c
void Cover(int x, int y, DWORD c, int a)
{
	if (a <= 0 || x < ClipL || x >= ClipR || y < ClipT || y >= ClipB) return;
	DWORD& p = CV[(size_t)y * CW + x];
	if (a >= 255) { p = c; return; }
	int ia = 255 - a;
	int r = (int)((((c >> 16) & 255) * a + ((p >> 16) & 255) * ia + 127) / 255);
	int g = (int)((((c >> 8) & 255) * a + ((p >> 8) & 255) * ia + 127) / 255);
	int b = (int)(((c & 255) * a + (p & 255) * ia + 127) / 255);
	p = ((DWORD)r << 16) | ((DWORD)g << 8) | (DWORD)b;
}

// the signed distance of a point (relative to the center) to a rounded rectangle (negative inside)
inline float SdRound(float px, float py, float hw, float hh, float r)
{
	float qx = (px < 0 ? -px : px) - (hw - r), qy = (py < 0 ? -py : py) - (hh - r);
	float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
	float m = qx > qy ? qx : qy;
	if (m > 0) m = 0;
	return sqrtf(ox * ox + oy * oy) + m - r;
}

// a rounded rectangle; ring <= 0: filled, otherwise only an outline of this thickness (inside of the rectangle)
void ShapeFill(int x, int y, int w, int h, float r, float ring, DWORD c)
{
	if (w <= 0 || h <= 0) return;
	if (r > w * 0.5f) r = w * 0.5f;
	if (r > h * 0.5f) r = h * 0.5f;
	if (r < 0) r = 0;
	float hw = w * 0.5f, hh = h * 0.5f, cx = x + hw, cy = y + hh;
	int x0 = x < ClipL ? ClipL : x, x1 = x + w > ClipR ? ClipR : x + w;
	int y0 = y < ClipT ? ClipT : y, y1 = y + h > ClipB ? ClipB : y + h;
	for (int j = y0; j < y1; j++)
		for (int i = x0; i < x1; i++)
		{
			float d = SdRound(i + 0.5f - cx, j + 0.5f - cy, hw, hh, r), cov;
			if (ring <= 0) cov = 0.5f - d;
			else { float a = d + ring * 0.5f; if (a < 0) a = -a; cov = ring * 0.5f + 0.5f - a; }
			if (cov <= 0) continue;
			Cover(i, j, c, cov >= 1.0f ? 255 : (int)(cov * 255.0f + 0.5f));
		}
}

// a disc (ring > 0: a circle line of this thickness)
void MDisc(float cx, float cy, float rad, DWORD c, float ring = 0)
{
	int x0 = (int)floorf(cx - rad - 1), x1 = (int)ceilf(cx + rad + 1), y0 = (int)floorf(cy - rad - 1), y1 = (int)ceilf(cy + rad + 1);
	if (x0 < ClipL) x0 = ClipL;
	if (y0 < ClipT) y0 = ClipT;
	if (x1 > ClipR) x1 = ClipR;
	if (y1 > ClipB) y1 = ClipB;
	for (int j = y0; j < y1; j++)
		for (int i = x0; i < x1; i++)
		{
			float dx = i + 0.5f - cx, dy = j + 0.5f - cy, d = sqrtf(dx * dx + dy * dy) - rad, cov;
			if (ring <= 0) cov = 0.5f - d;
			else { float a = d + ring * 0.5f; if (a < 0) a = -a; cov = ring * 0.5f + 0.5f - a; }
			if (cov <= 0) continue;
			Cover(i, j, c, cov >= 1.0f ? 255 : (int)(cov * 255.0f + 0.5f));
		}
}

// a line with round ends of the thickness t
void MLine(float x0, float y0, float x1, float y1, float t, DWORD c)
{
	float minx = x0 < x1 ? x0 : x1, maxx = x0 < x1 ? x1 : x0, miny = y0 < y1 ? y0 : y1, maxy = y0 < y1 ? y1 : y0;
	int bx0 = (int)floorf(minx - t - 1), bx1 = (int)ceilf(maxx + t + 1), by0 = (int)floorf(miny - t - 1), by1 = (int)ceilf(maxy + t + 1);
	if (bx0 < ClipL) bx0 = ClipL;
	if (by0 < ClipT) by0 = ClipT;
	if (bx1 > ClipR) bx1 = ClipR;
	if (by1 > ClipB) by1 = ClipB;
	float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy;
	for (int j = by0; j < by1; j++)
		for (int i = bx0; i < bx1; i++)
		{
			float px = i + 0.5f, py = j + 0.5f;
			float u = l2 > 0 ? ((px - x0) * dx + (py - y0) * dy) / l2 : 0;
			if (u < 0) u = 0;
			if (u > 1) u = 1;
			float qx = x0 + u * dx - px, qy = y0 + u * dy - py;
			float cov = t * 0.5f + 0.5f - sqrtf(qx * qx + qy * qy);
			if (cov <= 0) continue;
			Cover(i, j, c, cov >= 1.0f ? 255 : (int)(cov * 255.0f + 0.5f));
		}
}

// the colors of the program: the system ones (the gray of a window, the white of a field, the black of a text) become the colors of the theme
bool DefaultBack(DWORD raw) { return raw == C_FACE || raw == 0xFFFFFF; }
DWORD SkinBack(DWORD raw) { return (Material() && DefaultBack(raw)) ? TH.surface : raw; }
DWORD SkinText(DWORD raw, DWORD rawBack) { return (Material() && raw == 0 && DefaultBack(rawBack)) ? TH.onSurface : raw; }
